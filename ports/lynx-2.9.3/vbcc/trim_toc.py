"""Remove unused, file-local WarpOS TOC slots before Hunk assembly."""
from collections import Counter
from pathlib import Path
import re
import sys

# vbcc emits a TOC pointer even for string literals whose only use is a
# static initializer. The literal itself and its data relocations must stay.
# Never touch exported symbols or entries referenced from code or data.
label = re.compile(rb"@_l[0-9]+(?![a-zA-Z0-9_])")
slot = re.compile(rb"(?m)^@_(l[0-9]+):\n\s*\.long\s+\1\n")


def trim(source):
    counts = Counter(label.findall(source))
    return slot.sub(lambda m: b"" if counts[b"@_" + m[1]] == 1 else m[0], source)


if __name__ == "__main__":
    path = Path(sys.argv[1])
    path.write_bytes(trim(path.read_bytes()))
