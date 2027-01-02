"""Small transformations confined to a fresh copy of the offline tree."""
import re
import subprocess
from pathlib import Path


def edit(name, *edits):
    path = Path(name)
    text = path.read_bytes().decode('latin1')
    for old, new in edits:
        text, count = re.subn(old, new, text)
        if not count:
            raise ValueError(f'Staging tree changed: {path} / {old}')
    path.write_bytes(text.encode('latin1'))


def adapt():
    for name in 'mvwin wmove mvprintw mvwprintw mvscanw mvwscanw wsetscrreg'.split():
        edit(f'ui/{name}.c', ('short int ', 'short '))
    # NDK 3.2 R4 declares ConsoleBase, but RawKeyConvert's pragma wants
    # ConsoleDevice. Use the actual base provided by ACurses _data.c.
    edit('ui/acurses.h', ('<dos.h>', '<dos/dos.h>'),
         ('#include <proto/console.h>',
          '#include <proto/console.h>\nextern struct Library *ConsoleDevice;'))
    edit('ui/wrefresh.c', ('<dos.h>', '<dos/dos.h>'))
    # Preserve the Amiga ASL filter ABI even though the rest uses the stack.
    edit('ui/native_ui.c',
         (r'static ULONG filter_screen_mode\(register ULONG mode __asm\("a1"\)\)',
          '#undef __regargs\nstatic __regargs ULONG filter_screen_mode(__A1 ULONG mode)\n'
          '#define __regargs'))
    # Use the existing signal path. onbreak's return convention differs.
    edit('ui/initscr.c', (r'  int  BreakHandler\(\);', ''),
         ('#ifdef __GNUC__', '#if defined(__GNUC__) || defined(_DCC)'))

    # dc1 rejects declarations after a definition, and extra commas at
    # the end of a fully populated structure initializer.
    edit('md4c/md4c.c', (r'static void\* md_push_block_bytes\(MD_CTX\* ctx, int n_bytes\);', ''))
    edit('inc/Local.c', (r'const char \*HTHostName[^\n]*\n', ''),
         (r'#include "LocalURL\.inc"',
          'const char *HTHostName(void) { return "localhost"; }\n#include "LocalURL.inc"'))
    edit('www/SGML.c', (r'SGML_write,\n};', 'SGML_write\n};'))
    edit('www/HTPlain.c', (r'HTPlain_write,\n};', 'HTPlain_write\n};'))
    edit('www/HTMLDTD.c', (r'TABLESIZE\(entities\),', 'TABLESIZE(entities)'))

    # dcpp preserves newlines in pasted tokens, expands SELECT prematurely
    # and does not rescan the resulting HTML_*_ATTRIBUTES macros.
    edit('src/DefaultStyle.c', (r',\n\s+([A-Za-z0-9_]+, ")', r', \1'))
    for i in (0, 1):
        edit(f'www/src{i}_HTMLDTD.h',
             (r'#define ATTR_TYPE\(name\)', '#undef SELECT\n#define ATTR_TYPE(name)'),
             (r'ATTR_DATA\(([A-Z0-9_]+)\)', r'\1_attr, HTML_\1_ATTRIBUTES, \1_attr_type'))


# The 68000 has no long Bcc. Work only on DICE's generated HTML assembly.
OPPOSITE = {}
for pair in 'eq/ne cs/cc hi/ls gt/le lt/ge mi/pl'.split():
    a, b = ('b' + code for code in pair.split('/'))
    OPPOSITE[a] = b
    OPPOSITE[b] = a


def assemble_html(flags):
    subprocess.run(['dcpp', 'src/HTML.c', '-o', 'obj/HTML.i', *flags, '-3.2', '-//'],
                   check=True)
    subprocess.run(['dc1', 'obj/HTML.i', '-o', 'obj/HTML.a', '-mC', '-mD'], check=True)
    asm = Path('obj/HTML.a')
    lines = asm.read_bytes().decode('latin1').splitlines(True)
    # Switch dispatch uses 4-byte PC-relative slots. Use 6-byte absolute
    # jumps plus NOP, with a matching 8-byte stride in both 128-way tables.
    entries = 0
    for i, line in enumerate(lines):
        if re.match(r'\tjmp\tl\d+\(pc,d\d.w\)', line):
            if '\tasl.w\t#2,' not in lines[i - 1]:
                raise ValueError('Unexpected HTML switch layout')
            lines[i - 1] = lines[i - 1].replace('#2,', '#3,')
            j = i + 2
            while j < len(lines) and re.fullmatch(r'\tjmp\tl\d+\(pc\)\n', lines[j]):
                lines[j] = lines[j].replace('(pc)', '') + '\tnop\n'
                entries += 1
                j += 1
    if entries != 256:
        raise ValueError(f'Unexpected HTML switch table size {entries}')
    for attempt in range(10):
        asm.write_bytes(''.join(lines).encode('latin1'))
        cmd = ['das', '-oobj/HTML.o', str(asm), '-Nsrc/HTML.c']
        run = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        output = run.stdout.decode('latin1')
        if not run.returncode:
            if output:
                print(output)
            return
        errors = set(map(int, re.findall(r'L:(\d+) Error:44 Word offset out of range', output)))
        if not errors or any('Error:' in msg and 'Error:44 ' not in msg for msg in output.splitlines()):
            raise RuntimeError(output)
        # Re-evaluate the displacements after each widening pass.
        lines = asm.read_bytes().decode('latin1').splitlines(True)
        for j in sorted(errors):
            op, dest = lines[j - 1].split()
            if not re.fullmatch(r'l\d+', dest):
                raise ValueError(lines[j - 1])
            skip = f'wide{attempt}_{j}'
            cond = '' if op == 'bra' else f'\t{OPPOSITE[op]}\t{skip}\n'
            lines[j - 1] = f'{cond}\tjmp\t{dest}\n{skip}\n'
        print(f'HTML pass {attempt + 1}, widening {len(errors)} branches')
    raise RuntimeError('HTML branch expansion did not converge')
