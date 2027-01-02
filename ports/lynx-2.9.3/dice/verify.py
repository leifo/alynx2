"""Generate references from GCC and test both binaries in a 68000 vamos."""
import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

CASES = (
    ('HTML', 'TestDisplay.html', ['-nolist']),
    ('Markdown', 'TestMarkdown.md', ['-nolist']),
    ('AutoDoc', 'Test.doc', []),
    ('Guide', 'TestGuide', []),
)
BINS = ('ALocalGCC', 'ALynxLocal')


def require(condition, detail):
    if not condition:
        raise RuntimeError(detail)


def content(label, text):
    checks = {
        'HTML': ['ALynx 2 Display Test', 'Oppermänner', 'Text after script'],
        'Markdown': ['Markdown on the Amiga', 'Grüße', 'Right Amiga + 3',
                     '<b>This is not bold.</b>'],
        'AutoDoc': ['sample.library/Open', 'Test.doc#autodoc-2', 'Missing()'],
        'Guide': ['Guide contents', 'TestGuide?node=chapter'],
    }
    for needle in checks[label]:
        require(needle in text, f'{label} missing {needle}')
    require('SCRIPT MUST STAY HIDDEN' not in text, 'script became visible')
    if label == 'Guide':
        require('Selected chapter' not in text, 'chapter leaked into main node')
    if label == 'AutoDoc':
        require(text.count('#autodoc-1') == 2, 'missing AutoDoc cross-reference')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('kit', type=Path)
    parser.add_argument('--cycles', action='store_true', help='amitools 0.11.0, machine68k 0.5.3')
    parser.add_argument('--write', action='store_true', help='generate fresh GCC references')
    args = parser.parse_args()
    kit = args.kit.resolve()
    emulator = ['vamos']
    if args.cycles:
        emulator = [sys.executable, str(Path(__file__).with_name('count.py'))]

    def dump(binary, *opts, expected=0):
        with tempfile.TemporaryDirectory() as temp:
            cmd = emulator + ['-C', '68000', '--slice-cycles', '100000', '-m', '8192', '-s', '256',
                              '-V', f'PKG:{kit}', '-V', f'TESTTMP:{temp}',
                              '-a', 'PROGDIR:PKG:', '-a', 'T:TESTTMP:',
                              '-O', 'bsdsocket.library=mode:off', '--',
                              'PKG:' + binary, '-dump', *opts]
            r = subprocess.run(cmd, cwd=kit, capture_output=True, timeout=180)
        require(r.returncode == expected, (cmd, r.returncode, r.stderr[:500], r.stdout[:500]))
        count = re.findall(rb'^task-cycles=(\d+)$', r.stderr, re.M)
        if args.cycles:
            require(len(count) == 1, r.stderr[:500])
        return r.stdout.decode('utf-8'), int(count[0]) if count else None

    if args.cycles:
        print('Task cycles in order: GCC -Os, DICE-nx')
    for label, name, flags in CASES:
        ref = kit / 'Reference' / (label + '.txt')
        values = []
        for binary in BINS:
            text, cycles = dump(binary, *flags, 'PROGDIR:Tests/' + name)
            content(label, text)
            raw = text.encode('latin1')
            if args.write and binary == BINS[0]:
                ref.write_bytes(raw)
            require(raw == ref.read_bytes(), f'Mismatch {binary} {label}')
            values.append(cycles)
        print(label, 'PASS', len(raw), 'bytes', *(values if args.cycles else []))

    docs = [dump(binary, '-nolist', 'PROGDIR:Docs/lynx_help/Lynx_users_guide.html')
            for binary in BINS]
    require(docs[0][0] == docs[1][0] and len(docs[0][0]) > 150000 and
            'Lynx Users Guide v2.9.3' in docs[0][0], 'large HTML differs')
    print('BigHTML PASS', len(docs[0][0]), 'chars',
          *([item[1] for item in docs] if args.cycles else []))

    for binary in BINS:
        text, _ = dump(binary, 'file://localhost/PROGDIR/Tests/TestGuide?node=chapter')
        require('Selected chapter' in text, 'Guide chapter')
        text, _ = dump(binary)
        require('Lynx help files' in text, 'default help')
        text, _ = dump(binary, 'https://example.invalid/', expected=20)
        require('access' in text.lower(), 'offline refusal')
        print(binary, 'chapter, help, HTTPS refusal PASS')


if __name__ == '__main__':
    main()
