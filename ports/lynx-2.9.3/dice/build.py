"""Build the two browsers from separate copies of the same offline stage."""
import concurrent.futures
import os
from pathlib import Path
import shutil
import subprocess
import sys
import struct
import zipfile
import port

HERE = Path(__file__).resolve().parent
ROOT = Path.cwd()
STAGE = Path(sys.argv[1]).resolve()
KIT = ROOT / 'ALynxDICE'
CC = ['m68k-amigaos-gcc', '-mcrt=clib2', '-m68000']
DCC = ['dcc', '-Ttmp/', '-mD', '-mC']
SOURCES = [s.split()[-1] for s in (STAGE / 'SMakefile').read_text().splitlines()
           if s.strip().startswith('sc DEFINE ALYNX_LOCAL OBJECTNAME=offline/')]
OBJECTS = ['obj/' + Path(s).stem + '.o' for s in SOURCES]
if len(SOURCES) != 167 or len(set(map(str.lower, OBJECTS))) != len(SOURCES):
    raise ValueError('Unexpected local module list')
OPTIONS = (STAGE / 'SCOPTIONS').read_text().splitlines()
FLAGS = ['-I' + s.split('=')[1] for s in OPTIONS if s.startswith('INCLUDEDIR=')]
FLAGS += ['-D' + s.split()[1] for s in OPTIONS if s.startswith('DEFINE ')] + ['-DALYNX_LOCAL']
FLAGS += ['-Dgetenv=local_getenv', '-Dputenv=local_putenv']


def checked(args, target, dice=False):
    p = Path(target)
    p.unlink(missing_ok=True)
    result = subprocess.run(args)
    if result.returncode not in ((0, 5) if dice else (0,)) or not p.stat().st_size:
        raise RuntimeError(f'{target} failed, exit {result.returncode}')


def prepare(name, stamp):
    os.chdir(ROOT)
    Path(name).mkdir()
    os.chdir(name)
    for folder in ('src', 'inc', 'md4c', 'ui', 'www'):
        shutil.copytree(STAGE / folder, folder)
    for folder in ('sdk', 'obj', 'tmp'):
        Path(folder).mkdir()
    port.edit('ui/native_ui.c',
              (r'Intuition UI, bsdsocket\.library, HTTPS via AmiSSL \(020\+\)',
                f'Local documents only. {stamp}'))
    port.edit('inc/native_io.c', (r'ALYNX_SUFFIX " Lynx 2.9.3"', f'" Local {stamp} Lynx 2.9.3"'))


def gcc_unit(pair):
    src, obj = pair
    checked(CC + ['-std=c90', '-Os', '-fcommon', '-fno-strict-aliasing',
                  '-Wno-pointer-sign', *FLAGS, '-c', src, '-o', obj], obj)


def browsers():
    prepare('gcc', 'GCC -Os 68000')
    with concurrent.futures.ThreadPoolExecutor(int(os.environ.get('JOBS', '4'))) as pool:
        list(pool.map(gcc_unit, zip(SOURCES, OBJECTS)))
    shutil.copy(HERE / 'compat.c', '.')
    checked(CC + ['-std=c90', '-Os', '-c', 'compat.c', '-o', 'obj/compat.o'], 'obj/compat.o')
    checked(CC + ['-o', 'ALocalGCC', *OBJECTS, 'obj/compat.o', '-lm'], 'ALocalGCC')
    subprocess.run(['m68k-amigaos-strip', 'ALocalGCC'], check=True)
    shutil.copy('ALocalGCC', KIT)
    prepare('dice', 'DICE-nx 3.20.0 68000')
    port.adapt()
    for src, obj in zip(SOURCES, OBJECTS):
        if src == 'src/HTML.c':
            port.assemble_html(FLAGS)
        else:
            checked(DCC + FLAGS + ['-c', src, '-o', obj], obj, dice=True)
    shutil.copy(HERE / 'compat.c', '.')
    checked(DCC + ['-c', 'compat.c', '-o', 'obj/compat.o'], 'obj/compat.o', dice=True)
    Path('objects').write_text('\n'.join(OBJECTS + ['obj/compat.o']) + '\n')
    checked(DCC + ['@objects', '-lm', '-o', 'ALynxLocal'], 'ALynxLocal')
    shutil.copy('ALynxLocal', KIT)
    shutil.copy(HERE / 'Compare.c', '.')
    checked(DCC + ['Compare.c', '-o', 'DiceCompare'], 'DiceCompare')
    shutil.copy('DiceCompare', KIT)
    os.chdir(ROOT)
    for name in ('ALynxLocal', 'ALocalGCC', 'DiceCompare'):
        p = KIT / name
        if p.read_bytes()[:4] != b'\0\0\3\xf3':
            raise ValueError(f'{p} is not a Hunk executable')
        p.chmod(0o755)
        print(f'{name} {p.stat().st_size} bytes')


def package():
    for folder in ('Tests', 'Docs/lynx_help', 'Licenses'):
        shutil.copytree(STAGE / folder, KIT / folder)
    for file in ('lynx.cfg', 'ALynx.guide', 'ReadMe.info', 'lynx_bookmarks.html', 'Docs/ALynx-Guide.html'):
        shutil.copy(STAGE / file, KIT / file)
    shutil.copy('DICE-nx.txt', KIT / 'Licenses')
    (KIT / 'Results').mkdir()
    (KIT / 'Reference').mkdir()
    (KIT / 'Results' / 'ReadMe').write_text('Test outputs go here. Copy them before repeating a run.\n')
    # Reuse the IconX image. Distinct Workbench positions prevent overlap.
    positions = {'RunLocal': 33, 'CheckDumps': 143, 'Quick': 253, 'RunAll': 363, 'BigHTML': 473}
    for name, cmd in [('RunLocal', 'ALynxLocal -term=screen PROGDIR:Tests/TestDisplay.html'),
                      ('CheckDumps', 'DiceCompare'), ('Quick', 'DiceCompare quick'), ('RunAll', 'DiceCompare full'),
                      ('BigHTML', 'DiceCompare big')]:
        script = 'FailAt 21\nStack 262144\n' + cmd + '\n'
        if name != 'RunLocal':
            script += 'If WARN\n  Echo "Check failed"\n  Quit 20\nEndIf\n'
        (KIT / name).write_text(script)
        icon = bytearray((STAGE / 'RunLocal.info').read_bytes())
        if icon[:4] != bytes.fromhex('e3100001') or b'C:IconX' not in icon:
            raise ValueError('Unexpected project icon')
        struct.pack_into('>ii', icon, 58, positions[name], 6)
        (KIT / (name + '.info')).write_bytes(icon)


def source_archive():
    # Keep the staged build input inside a second ZIP. This avoids extracting
    # Unix source names on filesystems with the Amiga 30-character limit.
    with zipfile.ZipFile(KIT / 'Source.zip', 'w', compression=zipfile.ZIP_DEFLATED) as z:
        for name in ('ReadMe', 'README.md', 'Compare.c', 'build.sh', 'build.py',
                     'compat.c', 'count.py', 'ieee.patch', 'port.py', 'verify.py',
                     'reference.sha256'):
            z.write(HERE / name, 'dice/' + name)
        files = ['SCOPTIONS', 'SMakefile', 'lynx.cfg', 'ALynx.guide', 'ReadMe.info',
                 'RunLocal.info', 'lynx_bookmarks.html', 'Docs/ALynx-Guide.html']
        for d in ('src', 'inc', 'md4c', 'ui', 'www', 'Tests', 'Docs/lynx_help', 'Licenses'):
            files.extend(str(x.relative_to(STAGE)) for x in sorted((STAGE / d).rglob('*'))
                         if x.is_file() and x.suffix not in ('.orig', '.o', '.rej'))
        for name in files:
            z.write(STAGE / name, 'stage/' + name)
        z.write('DICE-nx.txt', 'dice/DICE-nx.txt')


if __name__ == '__main__':
    KIT.mkdir()
    browsers()
    package()
    source_archive()
