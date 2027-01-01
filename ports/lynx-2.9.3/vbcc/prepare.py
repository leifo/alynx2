"""Small vbcc adaptations on the staged, offline reader only."""
from pathlib import Path
import re
import sys

cpu = sys.argv[1]
root = Path("ALynxSC12")


def replace(file, old, new):
    path = root / file
    s = path.read_text("latin1")
    if old not in s:
        raise ValueError(f"{path} missing {old}")
    path.write_text(s.replace(old, new), "latin1")


if cpu == "68000":
    replace("ui/native_ui.c", "AmigaOS 3 / WarpOS - StormGCC 2.95.2", "AmigaOS 3 - vbcc")
    replace("ui/native_ui.c", "PowerPC 604 - local documents only", "68000 - local documents only")
    replace("inc/alynx_version.h", "PPC Local", "68k Local")
    replace("inc/alynx_version.h", "ALynxLocalPPC", "ALynxLocal68k")
    replace("src/LYMain.c", "AmigaOS 3; WarpOS; PowerPC", "AmigaOS 3; m68k")
    replace("src/LYMain.c", "PPC Local", "68k Local")
    replace("ui/amms-disabled.c", "WarpOS build", "vbcc build")
    # Local reader has no POSIX gettimeofday. Keep the integer arithmetic.
    # This is the progress indicator. Bench uses ReadEClock independently.
    replace("src/HTAlert.c", "    struct timeval tv;", "    unsigned long secs, micros;")
    replace("src/HTAlert.c", """    if (gettimeofday(&tv, (struct timezone *) 0) != 0)
        return;
    now = (unsigned long long) tv.tv_sec * 1000000UL + tv.tv_usec;""",
            """    extern void vbProgressTime(unsigned long *, unsigned long *);
    vbProgressTime(&secs, &micros);
    now = (unsigned long long) secs * 1000000UL + micros;""")
    # No locale calls on this target. Locale.library is optional on AROS.
    compat = Path("port/compat.c")
    s = compat.read_text()
    s = s.replace(" *UtilityBase, *LocaleBase;", " *UtilityBase;")
    s = s.replace("    LocaleBase=OpenLibrary(\"locale.library\",38);\n", "")
    s = s.replace("    if(LocaleBase) CloseLibrary(LocaleBase);\n", "")
    s = s.replace(" || !LocaleBase", "")
    if "LocaleBase" in s:
        raise ValueError("review 68k library dependencies")
    compat.write_text(s)
    with compat.open("a") as out:
        out.write("""
#include <proto/intuition.h>
void vbProgressTime(unsigned long *s, unsigned long *us) {
    CurrentTime(s, us);
}
""")
else:
    replace("ui/native_ui.c", "StormGCC 2.95.2", "vbcc")

    # -sc passes anonymous arguments on the stack. The WarpOS amiga.lib
    # stubs spill a *named* first tag from its register into that stack
    # slot. Some NDKs omit it in clib, unlike the Intuition declarations.
    # Overlay only this build's prototypes via -Iport, leaving the NDK intact.
    for library, functions in {
        "gadtools": ("CreateGadget", "GT_SetGadgetAttrs", "GT_GetGadgetAttrs",
                     "CreateMenus", "LayoutMenus", "GetVisualInfo", "DrawBevelBox"),
        "asl": ("AslRequestTags",),
    }.items():
        header = Path("clib", library + "_protos.h")
        text = (Path("ndk") / header).read_text("latin1")
        for name in functions:
            decl = re.compile(r"\b" + name + r"\s*\(([^();]*,\s*)\.\.\.\s*\)")
            match = decl.search(text)
            if not match:
                raise ValueError(f"{header}: check WarpOS prototype for {name}")
            last = match[1].rstrip(" ,\n\t").split(",")[-1].strip()
            if not re.fullmatch(r"(?:Tag|ULONG)(?:\s+\w+)?", last):
                text = text[:match.end(1)] + "ULONG tag1, " + text[match.end(1):]
        dest = Path("port") / header
        dest.parent.mkdir(exist_ok=True)
        dest.write_text(text, "latin1")
