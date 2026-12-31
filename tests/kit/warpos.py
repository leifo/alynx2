"""Compile one local WarpOS test executable and a matching vlink map."""
import os
from pathlib import Path


def build(exe, files, flags, checked):
    missing = [k for k in ("STORM_CC1", "WOS") if not os.getenv(k)]
    if missing:
        raise RuntimeError("WarpOS tests require " + ", ".join(missing))
    wos = Path(os.environ["WOS"]).resolve()
    lib = wos / "lib"
    work = exe.parent
    objects = []
    # The modern preprocessor handles the variadic macros used by fff.
    cpp = [os.getenv("HOST_CC", "gcc"), "-E", "-P", "-nostdinc", "-undef",
           "-D__VBCC__", "-D__PPC__", "-D__NOINLINE__", "-D__amigaos__",
           "-DAMIGA", "-D__reg(x)=", "-D__stdargs=", "-D__regargs=",
           *flags, "-I" + str(wos / "include")]
    if os.getenv("NDK"):
        cpp.append("-I" + str(Path(os.environ["NDK"]).resolve()))
    for index, src in enumerate(files):
        stem = work / str(index)
        c, asm, obj = [stem.with_suffix(ext) for ext in (".i", ".s", ".o")]
        checked([*cpp, src, "-o", c], work)
        checked([os.environ["STORM_CC1"], "-quiet", "-O1", "-mcpu=604",
                 "-fno-builtin", c, "-o", asm], work)
        checked(["vasmppc_std", "-quiet", "-m604", "-Fhunk", "-sdreg=2",
                 "-opt-branch", "-nowarn=62", "-o", obj, asm], work)
        objects.append(obj)
    checked(["vlink", "-bamigaehf", "-s", "-Rstd", "-Bstatic", "-Cvbcc",
             "-mrel", "-nostdlib", "-M" + str(exe.with_suffix(".map")),
             lib / "warpup.o", *objects, "-L" + str(lib), "-lamiga", "-lm",
             "-lvc", lib / "x.o", "-o", exe], work)
