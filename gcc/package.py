#!/usr/bin/env python3
"""Create separate distribution and source ZIPs for a native ALynx build."""

import subprocess
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile


ROOT = Path(__file__).resolve().parent.parent
RUNTIME = ROOT / "src_alynx/distr/ALynx"


def main():
    if subprocess.run(["git", "diff", "--quiet", "HEAD", "--"], cwd=ROOT).returncode:
        raise SystemExit("Package from a clean checkout to include the matching source.")
    commit = subprocess.check_output(
        ["git", "rev-parse", "HEAD"], cwd=ROOT, text=True
    ).strip()
    short_commit = subprocess.check_output(
        ["git", "rev-parse", "--short", commit], cwd=ROOT, text=True
    ).strip()
    executable = ROOT / "build-gcc/ALynx"
    binary = executable.read_bytes()
    if not binary.startswith(b"\x00\x00\x03\xf3") or short_commit.encode() not in binary:
        raise SystemExit("Build ALynx for the checked-out commit before packaging.")

    dist = Path("dist")
    (ROOT / dist).mkdir(exist_ok=True)
    distro_zip = dist / f"ALynx-2-AmigaOS3-{short_commit}.zip"
    source_zip = dist / f"ALynx2-Source-{short_commit}.zip"
    subprocess.run(
        ["git", "archive", "--format=zip", f"--prefix={source_zip.stem}/",
         f"--output={source_zip}", commit],
        cwd=ROOT,
        check=True,
    )

    with ZipFile(ROOT / distro_zip, "w", compression=ZIP_DEFLATED) as package:
        package.write(executable, "ALynx")
        for name in ("lynx.cfg", "jumps.html"):
            package.write(RUNTIME / name, name)
        for directory in ("lynx_help", "about_lynx"):
            for path in sorted((RUNTIME / directory).rglob("*")):
                if path.is_file():
                    package.write(path, path.relative_to(RUNTIME))
        for name in ("COPYING", "LICENSE-CURSES.md", "LICENSES.md", "TEST-AMIGA.md",
                     "TestDisplay.html", "example.html", "test.html", "version.md"):
            package.write(ROOT / name, name)
        package.write(ROOT / "src_alynx/WWW/Copyright.txt", "WWW-Copyright.txt")
        package.writestr("START-HERE.txt", f"""ALynx 2 | Native AmigaOS build | {short_commit}

Extract into a drawer and run ALynx from the AmigaShell.
Requires AmigaOS 3.0 or later and a 68020 or newer processor.
For an offline check, run ALynx TestDisplay.html.
Networking requires bsdsocket.library. HTTPS requires AmiSSL 6.2.
Read TEST-AMIGA.md for more checks.

Matching source archive: {source_zip.name}
Source: https://github.com/leifo/alynx2/tree/{commit}
""")
    print(distro_zip.as_posix())
    print(source_zip.as_posix())


if __name__ == "__main__":
    main()
