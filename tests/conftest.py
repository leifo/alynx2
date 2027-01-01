"""Project wiring. The code under kit/ has no knowledge of ALynx."""
import os
from pathlib import Path
import shutil
import subprocess

import pytest

from kit import Suite, add_options
from kit.pytest_support import bind

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parent
PORT = PROJECT / "ports" / "lynx-2.9.3"
CASES = HERE / "alynx"


def pytest_addoption(parser):
    add_options(parser)
    parser.addoption("--bench-source", type=Path, default=PORT / "bench03", help="ALynx Bench source directory")


def suite(config):
    files = [CASES / "native.c", CASES / "guide.c"]
    if config.getoption("bench_source"):
        files.append(CASES / "stream.c")
    return Suite(tuple(files), includes=(CASES / "stubs", PORT))


def extract(source, start, stop, output):
    """Use the production definitions, rejecting ambiguous or stale boundaries."""
    text = source.read_bytes()
    if text.count(start) != 1 or text.count(stop) != 1:
        raise ValueError(f"Check unit test boundaries in {source}")
    first = text.index(start)
    last = text.index(stop, first)
    line = text[:first].count(b"\n") + 1
    output.write_bytes(f'#line {line} "{source.name}"\n'.encode() + text[first:last])


def prepare(work, config):
    bench = config.getoption("bench_source")
    # The 2.9.3 build patches an older source file. Stage only that file
    # in the temporary tree, without fetching or building the browser.
    guide = work / "src" / "HTAmigaGuide.c"
    guide.parent.mkdir()
    shutil.copyfile(PROJECT / "src_alynx/WWW/Library/lala" / guide.name, guide)
    # A --basetemp under the checkout must also act as an independent root.
    env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
    env["GIT_CEILING_DIRECTORIES"] = str(work.parent)
    for name in ("intuition", "xfd", "guide-charset", "local-reader"):
        subprocess.run(["git", "apply", "--include=src/HTAmigaGuide.c",
                        PORT / (name + ".patch")], cwd=work, check=True, env=env)
    extract(guide, b"struct GuideInput {", b"static char *word(", work / "guide_reader.inc")
    if bench:
        if not all((bench / f).is_file() for f in ("bench.h", "bench_io.inc")):
            raise pytest.UsageError("--bench-source must point to a benchmark source directory")
        shutil.copyfile(bench / "bench.h", work / "bench.h")
        extract(bench / "bench_io.inc", b"int benchBufferKiB,", b"ULONG benchHz,",
                work / "stream_reader.inc")


pytest_generate_tests, unity_binary = bind(suite, prepare)
