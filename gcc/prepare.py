#!/usr/bin/env python3
"""Extract WWW helpers from original archive, preserving original sources."""
import pathlib, sys, tarfile, shutil
root = pathlib.Path(__file__).resolve().parent.parent
out = pathlib.Path(sys.argv[1])
(out / "wwwlib").mkdir(parents=True, exist_ok=True)
with tarfile.open(root / "alyadd.tgz") as archive:
    wanted = {"sleep.c", "getstring.c", "waitanykey.c", "showversion.c",
              "popupmessage.c", "popupask.c", "drawcolorized.c", "boxup.c", "wwwlib.h"}
    for m in archive.getmembers():
        p = pathlib.PurePosixPath(m.name)
        if p.parent.name.lower() == 'wwwlib' and p.name.lower() in wanted and m.isfile():
            (out / 'wwwlib' / p.name.lower()).write_bytes(archive.extractfile(m).read())
            wanted.remove(p.name.lower())
        elif p.name.lower() == "wwwcurses.h" and p.parent.name.lower() == "include" and m.isfile():
            (out / 'wwwlib' / p.name).write_bytes(archive.extractfile(m).read())
    if wanted:
        raise SystemExit(f"Missing helper source: {wanted}")
# The historical Amiga filesystem ignores case; GCC's Linux host does not.
# Generate aliases for the include spelling in the historical sources.
dirs = [root / "src_alynx/src", root / "src_alynx/WWW/Library/lala",
        root / "src_alynx", root / "src_curses", out / "wwwlib"]
aliases = out / "include"
aliases.mkdir(exist_ok=True)
headers = {}
for d in dirs:
    for p in d.glob("*.h"):
        headers.setdefault(p.name.lower(), p.resolve())
import re
for d in dirs:
    for p in list(d.glob("*.c")) + list(d.glob("*.h")):
        for name in re.findall(r'#\s*include\s*[<"]([^>"]+)[>"]', p.read_text(encoding="latin1")):
            if name in ("version.h", "VERSION.h") or "/" in name:
                continue
            if name.lower() in headers:
                dest = aliases / name
                if not dest.exists():
                    dest.symlink_to(headers[name.lower()])
h = out / "wwwlib" / "wwwlib.h"
text = h.read_text(encoding="latin1")
text = re.sub(r"(?m)^.*\bvoid sleep\s*\([^\n]*$", "/* sleep is supplied by libnix. */", text)
h.write_text(text, encoding="latin1")
(out / ".prepared").touch()
