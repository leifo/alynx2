"""Install only the frozen 0.2 inputs from a local benchmark drawer."""
from pathlib import Path
import hashlib
import shutil
import sys

HERE = Path(__file__).resolve().parent


def install(source, dest):
    for line in (HERE / 'fixtures.sha256').read_text().splitlines():
        sha, name = line.split()
        path = source / name
        if hashlib.sha256(path.read_bytes()).hexdigest() != sha:
            raise ValueError(f'Wrong 0.2 fixture: {path}')
        (dest / name).parent.mkdir(exist_ok=True, parents=True)
        shutil.copyfile(path, dest / name)
    shutil.copytree(source / 'Notices', dest / 'Notices')
    (dest / 'Source').mkdir(exist_ok=True)
    shutil.copyfile(HERE / 'CheckCSV.py', dest / 'Source/CheckCSV.py')


if __name__ == '__main__':
    install(Path(sys.argv[1]), Path(sys.argv[2]))
