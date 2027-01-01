"""Package a private A4000 comparison from four local Bench 0.3 builds."""
from pathlib import Path
import argparse
import hashlib
import shutil
import sys
import zipfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "bench03"))
from fixtures import install

BUILDS = {
    "GCC000": ("gcc000/work.*/ALynx/ALynx", "GCC16-INT"),
    "VB000": ("vb000/VB000", "vbcc-mix-INT"),
    "GCCPPC": ("gccppc/ALynxPPC", "GCC16-O2"),
    "VBPPC": ("vbppc/VBPPC", "vbcc-mix"),
}


def runner(out, label, programs):
    for action, extra in (("Quick", " -benchquick"), ("Run", "")):
        lines = ["FailAt 5", "Stack 262144", "If NOT EXISTS results",
                 "  MakeDir results", "EndIf"]
        for name in programs:
            path = f"results/{action}-{name}.csv"
            lines += [f"If EXISTS {path}", f'  Echo "Move {path} before repeating the test."',
                      "  Quit 10", "EndIf"]
        for name in programs:
            path = f"results/{action}-{name}.csv"
            lines += [f'Echo "{name} -> {path}"', f"Protect {name} +e"]
            if name.endswith("PPC"):
                lines.append(f"{name} -wosprobe")
            lines.append(f"{name} -benchmark {path}{extra}")
        lines.append('Echo "Done. Keep the CSV files in results with SHA256SUMS."')
        (out / (action + label)).write_text("\n".join(lines) + "\n", encoding="ascii")


def pack(root, source, out, vbppc_only=False):
    out.mkdir()
    install(source, out)
    for name, (pattern, build) in BUILDS.items():
        if vbppc_only and name != "VBPPC":
            continue
        binary, = root.glob(pattern)
        data = binary.read_bytes()
        if data[:4] != bytes.fromhex("000003f3") or f",{build},".encode() not in data:
            raise ValueError(f"{binary} is not the expected {build} Hunk")
        shutil.copyfile(binary, out / name)
        (out / name).chmod(0o755)
    if vbppc_only:
        folder = "ALynx-VBPPC"
        runner(out, "VBPPC", ["VBPPC"])
        (out / "TestUI").write_text(
            "FailAt 5\nStack 262144\nProtect VBPPC +e\nVBPPC -wosprobe\n"
            "VBPPC -cfg=PROGDIR:lynx.cfg -term=screen PROGDIR:Docs/Warp3D.doc\n",
            encoding="ascii")
        shutil.copyfile(HERE / "ReadMe.vbppc", out / "ReadMe")
    else:
        folder = "ALynx-VBCC"
        runner(out, "All", list(BUILDS))
        runner(out, "68k", ["GCC000", "VB000"])
        runner(out, "PPC", ["GCCPPC", "VBPPC"])
        runner(out, "VB", ["VB000", "VBPPC"])
        shutil.copyfile(HERE / "ReadMe.amiga", out / "ReadMe")
    files = sorted(p for p in out.rglob("*") if p.is_file())
    manifest = out / "SHA256SUMS"
    manifest.write_text("".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(out)}\n"
                                for p in files))
    with zipfile.ZipFile(str(out) + ".zip", "x", zipfile.ZIP_DEFLATED) as z:
        z.mkdir(f"{folder}/results/")
        for path in files + [manifest]:
            if len(path.name) > 30:
                raise ValueError(path)
            z.write(path, f"{folder}/" + str(path.relative_to(out)))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ["build_root", "fixtures", "output"]:
        parser.add_argument(key, type=Path)
    parser.add_argument("--vbppc-only", action="store_true")
    args = parser.parse_args()
    pack(args.build_root, args.fixtures, args.output, args.vbppc_only)
