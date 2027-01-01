"""Recreate the WarpOS sources in an empty build directory."""
from pathlib import Path
import hashlib
import os
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
PORT = HERE.parent
ROOT = PORT.parents[1]
sys.path.insert(0, str(PORT / 'sasc'))
import prepare as sc

def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)

def extract(name, url, expected):
    cache = Path(os.environ.get('DOWNLOADS', 'downloads')).resolve()
    cache.mkdir(parents=True, exist_ok=True)
    file = cache / name
    if not file.exists():
        run('curl', '-fsSL', '--retry', '2', url, '-o', file)
    if hashlib.sha256(file.read_bytes()).hexdigest() != expected:
        raise ValueError(f'Check the downloaded archive {file}')
    run('tar', 'xf', file)

def copy(src, dest):
    shutil.copyfile(src, dest)

extract('lynx2.9.3.tar.bz2',
        'https://invisible-island.net/archives/lynx/tarballs/lynx2.9.3.tar.bz2',
        '174b7f2866a60f3247ba75f5c7dbb10b124aede4a1359312de15f3bfebd2050f')
extract('v0.6.0', 'https://codeload.github.com/mity/md4c/tar.gz/refs/tags/v0.6.0',
        '4d151298125a81da3b2efa2e0eed8bdb7a9318569804e4fa4d7a2375ab83ef70')
lynx = Path('lynx2.9.3')
md = Path('md4c-0.6.0')
out = Path('base')
inc = out / 'inc'
def patch(name):
    run('patch', '--batch', '--fuzz=0', '-d', lynx, '-p1', '-i', PORT / (name + '.patch'))

patch('amiga-clib2')
patch('amiga-amissl')
copy(PORT / 'amiga_tls.inc', lynx / sc.WWW / 'amiga_tls.inc')
for name in ['HTAmigaGuide.c', 'HTAmigaGuide.h', 'HTAutoDoc.c']:
    copy(ROOT / 'src_alynx/WWW/Library/lala' / name, lynx / 'src' / name)
for name in ['intuition', 'network', 'xfd', 'guide-charset', 'markdown', 'cpu', 'usability', 'local-reader']:
    patch(name)
copy(PORT / 'HTMarkdown.c', lynx / 'src/HTMarkdown.c')

for d in [lynx, PORT, md / 'src', HERE / 'config']:
    sc.headers(d, inc)
sc.headers(ROOT / 'gcc/mb', inc / 'mb')
for src in [ROOT / 'gcc/alynx_version.h', ROOT / 'src_alynx/src/LYWebSearch.h',
            PORT / 'include/curses.h']:
    copy(src, inc / src.name)
copy(PORT / 'sasc/sockets.h', inc / 'sc_socket.h')
tables = lynx / 'src/chrtrans'
generated = out / 'src/chrtrans'
sc.headers(tables, generated)
run('gcc', '-Isrc', '-Isrc/chrtrans', '-IWWW/Library/Implementation', '-I.',
    'src/chrtrans/makeuctb.c', '-o', 'makeuctb', cwd=lynx)
copy(lynx / 'makeuctb', generated / 'makeuctb')
(generated / 'makeuctb').chmod(0o755)
for table in sorted(tables.glob('*.tbl')):
    run('./makeuctb', Path('../../..') / table, table.stem + '.h', cwd=generated)

(generated / 'makeuctb').unlink()
groups = {'src':lynx/'src', 'www':lynx/sc.WWW, 'ui':ROOT/'src_curses', 'md4c':md/'src'}
for group, folder in groups.items():
    sc.headers(folder, out / group)
names = [n.split('/', 1)[1] for n in (HERE/'files').read_text().splitlines()
         if n.startswith('ALynxSC12/')]
names.extend('www/'+n+'.c' for n in ['HTFTP','HTTLS','HTTelnet','HTFinger','HTGopher'])
names.append('inc/native_xfd.c')
sources = {}
for name in names:
    group, unit = name.split('/')
    if name == 'inc/LYWebSearch.c':
        src = ROOT / 'src_alynx/src' / unit
    elif name == 'ui/amms-disabled.c':
        src = ROOT / 'gcc' / unit
    else:
        src = groups.get(group, PORT) / unit
    sources[name] = src
    copy(src, out / name)
sc.adapt(out)
sc.local_viewer(out, sources)
for file in (PORT / 'tests').iterdir():
    copy(file, out / file.name)
# WarpOS still places its help and test files beside the program.
cfg = (PORT / 'lynx.cfg').read_bytes().replace(b'PROGDIR/Docs/lynx_help/', b'PROGDIR/lynx_help/')
cfg = cfg.replace(b'PROGDIR:Tests/', b'PROGDIR:').splitlines(keepends=True)
(out / 'lynx.cfg').write_bytes(b''.join(l for l in cfg if not l.startswith((b'HOMEPAGE:', b'SEARCH:'))))
