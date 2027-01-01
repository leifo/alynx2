"""Small, project-independent Unity Fixture + fff builds for pytest."""
from __future__ import annotations

import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from dataclasses import dataclass

HERE = Path(__file__).resolve().parent
UNITY = HERE / "vendor" / "unity"
TARGETS = ("host", "68000", "68020", "68060", "ppc")
CASE = re.compile(r"^\s*TEST\(\s*(\w+)\s*,\s*(\w+)\s*\)", re.MULTILINE)


def add_options(parser):
    group = parser.getgroup("Amiga C tests")
    group.addoption("--amiga-target", action="append", choices=(*TARGETS, "all"),
                    help="Target to compile and run (repeatable, default host)")
    group.addoption("--amiga-out", type=Path, help="Also retain binaries in this directory")


def targets(config):
    requested = config.getoption("amiga_target") or ["host"]
    return TARGETS if "all" in requested else tuple(dict.fromkeys(requested))


def checked(command, cwd):
    """Keep compiler and runner diagnostics visible on pytest failures."""
    try:
        result = subprocess.run(command, cwd=cwd, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=90)
    except FileNotFoundError as e:
        raise RuntimeError(f"Missing test tool {command[0]}") from e
    output = result.stdout.decode("latin-1")
    if result.returncode:
        raise RuntimeError(f"{command[0]} exited with {result.returncode}\n{output}")
    return output


@dataclass(frozen=True)
class Suite:
    tests: tuple[Path, ...]
    sources: tuple[Path, ...] = ()
    includes: tuple[Path, ...] = ()
    flags: tuple[str, ...] = ()

    def cases(self):
        names = []
        for source in self.tests:
            found = CASE.findall(source.read_text(encoding="utf-8"))
            if not found:
                raise ValueError(f"No TEST(group, name) in {source}")
            names.extend(group + "." + name for group, name in found)
        if not names or len(set(names)) != len(names):
            raise ValueError("Empty suite or duplicate Unity test names")
        return names

    def build(self, target, work, export=None):
        work = work.resolve()
        runner = work / "runner.c"
        calls = "".join(f"    RUN_TEST_CASE({case.replace('.', ', ')});\n"
                        for case in self.cases())
        runner.write_text(
            '#include "amiga_test.h"\nDEFINE_FFF_GLOBALS;\n'
            'static void run_all(void)\n{\n' + calls + '}\n'
            'int main(int argc, char **argv)\n{\n'
            '    return UnityMain(argc, (const char **)argv, run_all);\n}\n',
            encoding="ascii")
        files = [runner, *self.tests, *self.sources, UNITY / "unity.c",
                 UNITY / "unity_fixture.c", UNITY / "unity_memory.c"]
        includes = (HERE, UNITY, HERE / "vendor" / "fff", work, *self.includes)
        flags = ["-std=gnu89", "-DUNITY_EXCLUDE_FLOAT",
                 *("-I" + str(p.resolve()) for p in includes), *self.flags]
        exe = work / ("tests-" + target)
        if target == "ppc":
            from .warpos import build
            build(exe, files, flags, checked)
        else:
            if target == "host":
                cc = [os.getenv("HOST_CC", "cc"), "-O1"]
            elif target in ("68000", "68020", "68060"):
                cc = [os.getenv("M68K_CC", "m68k-amigaos-gcc"), "-mcrt=clib2",
                      "-m" + target, "-msoft-float", "-Os"]
            else:
                raise ValueError(target)
            checked([*cc, *flags, *files, "-lm", "-o", exe], work)
        if export:
            export.mkdir(parents=True, exist_ok=True)
            shutil.copy2(exe, export / exe.name)
            if target == "ppc":
                shutil.copy2(exe.with_suffix(".map"), export / "tests-ppc.map")
        return Binary(exe, target)


@dataclass(frozen=True)
class Binary:
    path: Path
    target: str

    def check(self, case):
        group, name = case.split(".")
        args = ["-v", "-G", group, "-N", name]
        if self.target == "host":
            command = [self.path]
        elif self.target == "ppc":
            command = [sys.executable, HERE / "ppc_run.py", self.path]
        else:
            # vamos currently uses a 68040 model for the 68060 binary.
            cpu = "68040" if self.target == "68060" else self.target
            command = [os.getenv("VAMOS", "vamos"), "-C", cpu, "-m", "10000",
                       "-s", "256", "-V", f"PKG:{self.path.parent}",
                       "-a", "PROGDIR:PKG:", "--", "PKG:" + self.path.name]
        out = checked([*command, *args], self.path.parent)
        # Unity returns 0 even if a filter selected nothing or a test was ignored.
        if (f"TEST({group}, {name})" not in out or
                not re.search(r"^1 Tests 0 Failures 0 Ignored\s*$", out, re.M)):
            raise AssertionError(f"Expected exactly one passing test for {case}\n{out}")
