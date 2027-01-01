"""Pack a private Bench 0.3 kit from local builds. No network access."""
from pathlib import Path
import argparse
import hashlib
import shutil
import zipfile

from fixtures import install

HERE = Path(__file__).resolve().parent
PPC = {'PPC': 'GCC16-O2', 'P2L': 'GCC16-O2-LTO',
       'PsL': 'GCC16-Os-LTO', 'Old': 'Storm295-O1'}
CPUS = {'000': '68000', '020': '68020', '060': '68060', 'FP': 'float'}


def runner(out, label, variants, extra=''):
    for action, flag in [('Quick', '-benchquick'), ('Run', '-benchmark')]:
        lines = ['FailAt 5', 'Stack 262144', 'Echo "ALynx 0.3 - PAL 640x256 - Esc cancels"']
        for variant in variants:
            name = 'ALynx' + variant
            lines += [f'Echo "{name} {flag}{extra}"', f'Protect {name} +e']
            if variant in PPC:
                lines += [name + ' -wosprobe']
            lines += [name + ' ' + flag + extra]
        if label == 'All':
            lines += ['If EXISTS ALynxLocal', '  Echo "Optional SAS/C build"',
                      '  Protect ALynxLocal +e', '  ALynxLocal ' + flag, 'EndIf']
        lines += ['Echo "Done. Save all RAM:ALynx03-*.csv files before reboot."']
        (out / (action + label)).write_text('\n'.join(lines) + '\n', encoding='ascii')


def pack(root, source, out):
    out.mkdir()
    install(source, out)
    for code, directory in CPUS.items():
        binary, = (root / directory).glob('work.*/ALynx/ALynx')
        label = '68000' if code == 'FP' else directory
        arithmetic = 'FLOAT' if code == 'FP' else 'INT'
        stamp = binary.with_name('BUILD.txt').read_text()
        kind = 'float' if code == 'FP' else 'integer'
        if f'CPU {label}, {kind},' not in stamp:
            raise ValueError(stamp)
        if ('GCC16-' + arithmetic).encode() not in binary.read_bytes():
            raise ValueError(directory)
        shutil.copyfile(binary, out / ('ALynx' + code))
    for code, profile in PPC.items():
        binary = root / profile / 'ALynxPPC'
        if (',' + profile + ',').encode() not in binary.read_bytes():
            raise ValueError(profile)
        shutil.copyfile(binary, out / ('ALynx' + code))
    variants = [*CPUS, *PPC]
    for code in variants:
        runner(out, code, [code])
    runner(out, '68k', list(CPUS)[:3])
    runner(out, 'Warp', list(PPC))
    runner(out, 'All', variants)
    for k in (4, 16, 32):
        runner(out, f'{k}K', variants, f' -benchbuf {k}')
    shutil.copyfile(HERE / 'ReadMe.amiga', out / 'ReadMe')
    paths = sorted(f for f in out.rglob('*') if f.is_file())
    sums = [f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(out)}\n' for f in paths]
    (out / 'SHA256SUMS').write_text(''.join(sums))
    with zipfile.ZipFile(str(out) + '.zip', 'x', zipfile.ZIP_DEFLATED) as z:
        for path in paths + [out / 'SHA256SUMS']:
            if len(path.name) > 30:
                raise ValueError(path)
            z.write(path, 'ALynx-Bench/' + str(path.relative_to(out)))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ['build_root', 'fixtures', 'output']:
        parser.add_argument(key, type=Path)
    args = parser.parse_args()
    pack(args.build_root, args.fixtures, args.output)
