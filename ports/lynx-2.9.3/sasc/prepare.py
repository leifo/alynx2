"""Generate a native SAS/C project from one completed Lynx 2.9.3 build."""
import argparse
from pathlib import Path
import shutil
import subprocess
import zipfile

HERE = Path(__file__).resolve().parent
PORT = HERE.parent
ROOT = PORT.parents[1]
WWW = Path('WWW/Library/Implementation')
HOT = ('SGML', 'HTML', 'GridText', 'UCAux', 'HTChunk')


def headers(source, target):
    target.mkdir(parents=True, exist_ok=True)
    for pattern in ('*.h', '*.inc'):
        for f in source.glob(pattern):
            shutil.copyfile(f, target / f.name)


def edit(file, *changes):
    # Some of the original sources are Latin-1. Preserve every other byte.
    text = file.read_bytes().decode('latin1')
    for old, new in changes:
        if old not in text:
            raise ValueError(f'{file.name}: missing {old!r}, review the SAS/C port')
        text = text.replace(old, new)
    file.write_bytes(text.encode('latin1'))


def adapt(out):
    inc, www, ui = out / 'inc', out / 'www', out / 'ui'
    cfg = inc / 'lynx_cfg.h'
    flags = """ALLOCA ALLOCA_H ATOLL CTERMID GETGROUPS GETPWUID GETUID
        INTTYPES_H LANGINFO_CODESET LONG_LONG LSTAT MKDTEMP POPEN PWD_H SETUID
        STDINT_H STRINGS_H SYSLOG_H SYS_FCNTL_H SYS_FILIO_H SYS_WAIT_H TERMIOS_H
        TRUNCATE UNISTD_H UNSETENV USLEEP VASPRINTF WCHAR_H"""
    edit(cfg, ('/PROGDIR/', 'PROGDIR:'), ('"/PROGDIR"', '"PROGDIR:"'))
    with cfg.open('a') as f:
        f.write('\n/* Exclude clib2 feature probes for SAS/C. */\n')
        for flag in flags.split():
            f.write('#undef HAVE_' + flag + '\n')
        f.write('#undef USE_LOCALE_CHARSET\n')
        f.write('#ifdef __SASC\n#define intptr_t long\n#else\n#include <stdint.h>\n#endif\n')

    # Use the actual curses header for UI sources and a BOOL wrapper for Lynx.
    (inc / 'amiga_tls.inc').unlink()  # HTTLS.c uses its local, adapted copy.
    shutil.copyfile(ui / 'curses.h', ui / 'acscreen.h')
    edit(inc / 'userdefs.h', ('#define TEMP_SPACE "/T/"', '#define TEMP_SPACE "T:"'))
    edit(out / 'src/LYUtils.c', ('StrAllocCopy(HomeDir, "/T");', 'StrAllocCopy(HomeDir, "T:");'))
    edit(inc / 'curses.h', ('#include_next <curses.h>', '#include <acscreen.h>'))
    edit(inc / 'native_compat.h', ('#include <strings.h>\n', ''),
         ('#include <unistd.h>\n', ''), ('#define UtilityBase __UtilityBase\n', ''),
         ('extern void __check_abort(void);\n#define chkabort __check_abort', ''))
    for src in ui.glob('*.c'):
        src.write_bytes(b'#include <native_compat.h>\n' + src.read_bytes())
    hook = 'static ULONG filter_screen_mode(register ULONG mode __asm("a1"))'
    sc_hook = 'static __asm ULONG filter_screen_mode(register __a1 ULONG mode)'
    edit(ui / 'native_ui.c', (hook, f'#ifdef __SASC\n{sc_hook}\n#else\n{hook}\n#endif'))
    edit(ui / 'native_appicon.c', ('static struct Library *app_icon_base', 'struct Library *IconBase'),
         ('app_icon_base', 'IconBase'), ('app_wb_base', 'WorkbenchBase'), ('char path[];', 'char path[1];'))
    edit(ui / 'native_clipboard.c', ('static struct Library *clipboard_iff_base;', 'struct Library *IFFParseBase;'),
         ('clipboard_iff_base', 'IFFParseBase'))
    edit(ui / 'amms-disabled.c', ('in GCC build', 'in SAS/C build'))
    edit(inc / 'LYWebSearch.c', ('#include <strings.h>', ''),
         ('strncasecmp(', 'strnicmp('), ('strcasecmp(', 'stricmp('))
    io = inc / 'native_io.c'
    code = io.read_text()
    io.write_text(code[:code.index('/* A URL query')] + code[code.index('const char ALynxVersion'):])
    for src in (out / 'md4c').glob('*.c'):
        src.write_bytes(src.read_bytes().replace(b'static inline ', b'static ')
                        .replace(b'#include <stdint.h>', b''))

    # Keep the lazy open and CPU check. Replace only clib2 ownership and ABI.
    net = inc / 'native_network.c'
    code = net.read_text()
    code = code[code.index('#include'):code.index('/* Same exit priority')] + code[code.index('void NativeNetworkClose'):]
    net.write_text(code)
    edit(net, ('#include <strings.h>', '#include <string.h>\n#include <stdlib.h>\nstatic void NativeNetworkClose(void);'),
         ('strncasecmp(', 'strnicmp('), ('__SocketBase', 'SocketBase'), ('void NativeNetworkClose(void)\n{', 'static void NativeNetworkClose(void)\n{'),
         ('SocketBaseTagList(tags))', '(SocketBaseTagList(tags) || atexit(NativeNetworkClose)))'),
         ('extern void __close_all_files(void);\n', ''),
         ('        __close_all_files();\n', ''))
    edit(www / 'amiga_tls.inc', ('clib2 build', 'SAS/C build'),
         ('#include <sys/clib2_io.h>', '''#ifdef __SASC
#include <dos.h>
/* AmiSSL SDK section 11. The low half of the 64-bit options goes in D1. */
#define INIT_SSL() (putreg(REG_D1, 0), OPENSSL_init_ssl(0, NULL))
#else
#define INIT_SSL() OPENSSL_init_ssl(0, NULL)
#endif'''), ('__SocketBase', 'SocketBase'),
         ('    struct _fd *descriptor = __get_fd(fd);\n', ''),
         ('!descriptor || !(descriptor->fd_Flags & FDF_IS_SOCKET)', 'fd < 0'),
         ('descriptor->fd_Socket', 'fd'),
         ('if (OPENSSL_init_ssl(0, NULL)', 'if (INIT_SSL()'))
    edit(www / 'www_tcp.h', ('#endif /* TCP_H */', '#include <sc_socket.h>\n#endif /* TCP_H */'))
    edit(www / 'HTFTP.c', ('close(new_socket);', 'NETCLOSE(new_socket);'))


def generate(work, out):
    upstream = work / 'lynx2.9.3'
    build = work / 'lynx'
    obj = work / 'ui'
    if not (work / 'ALynx/ALynx').is_file():
        raise ValueError('Pass the completed work.* directory printed by build.sh')
    out.mkdir(parents=True)
    for f in (work / 'ALynx').iterdir():
        if f.is_dir():
            shutil.copytree(f, out / f.name)
        elif f.name not in ('ALynx', 'START-HERE.txt', 'Lynx-2.9.3.md'):
            shutil.copyfile(f, out / f.name)
    for name in ('SCOPTIONS', 'SMakefile', 'README.md'):
        shutil.copyfile(HERE / name, out / name)
    shutil.copytree(HERE / 'probe', out / 'probe')
    for ext in ('.h', '.c'):
        name = 'HTChunk' + ext
        shutil.copyfile(upstream / WWW / name, out / 'probe' / name)
    (out / 'probe/UCMap.h').write_text('typedef long UCode_t;\n')
    (out / 'probe/LYLeaks.h').write_text('/* No leak tracing in this test. */\n')
    (out / 'sdk').mkdir()
    (out / 'sdk/ReadMe').write_text('Add SDK headers here. See README.md in the parent drawer.\n')
    (out / 'obj').mkdir()
    (out / 'obj/ReadMe').write_text('SAS/C objects go here.\n')
    inc = out / 'inc'
    for folder in (upstream, build, PORT, work / 'include'):
        headers(folder, inc)
    headers(ROOT / 'gcc/mb', inc / 'mb')
    headers(upstream / 'src/chrtrans', out / 'src/chrtrans')
    headers(build / 'src/chrtrans', out / 'src/chrtrans')
    if not (out / 'src/chrtrans/cp1250_uni.h').is_file():
        raise ValueError('Missing generated character tables')
    for f in (ROOT / 'gcc/alynx_version.h', obj / 'include/alynx_build.h'):
        shutil.copyfile(f, inc / f.name)
    shutil.copyfile(HERE / 'sockets.h', inc / 'sc_socket.h')
    # Never embed the build host's configure cache or private directory names.
    edit_cache(inc / 'cfg_defs.h')
    sources = {}
    groups = [
        ('src', upstream / 'src', build / 'src'),
        ('www', upstream / WWW, build / WWW),
        ('ui', ROOT / 'src_curses', obj / 'curses'),
        ('md4c', work / 'md4c-0.6.0/src', None),
    ]
    for group, source, objects in groups:
        headers(source, out / group)
        names = sorted(p.stem for p in objects.glob('*.o')) if objects else ['entity', 'md4c', 'md4c-html']
        if not names:
            raise ValueError('Missing objects in ' + str(objects))
        for name in names:
            sources[group + '/' + name + '.c'] = source / (name + '.c')
    sources['ui/amms-disabled.c'] = ROOT / 'gcc/amms-disabled.c'
    sources['inc/LYWebSearch.c'] = ROOT / 'src_alynx/src/LYWebSearch.c'
    for name in ('native_network.c', 'native_io.c', 'native_xfd.c'):
        sources['inc/' + name] = PORT / name
    for target, source in sources.items():
        shutil.copyfile(source, out / target)
    adapt(out)
    makefiles(out, sources)


def edit_cache(path):
    text = path.read_text()
    for name, key, value in (('config_cache', 'compiler', 'SAS/C'),
                             ('config_defines', 'ALYNX_293', '1')):
        marker = '} ' + name + '[] = {'
        start = text.index(marker) + len(marker)
        end = text.index('};', start)
        text = text[:start] + '\n\t{ "' + key + '", "' + value + '" },\n' + text[end:]
    path.write_text(text)


def makefiles(out, sources):
    objects = {Path(f).stem: 'obj/' + Path(f).stem + '.o' for f in sources}
    if len(set(s.lower() for s in objects)) != len(sources):
        raise ValueError('Duplicate object name on AmigaDOS')
    with (out / 'SMakefile').open('a') as mk:
        mk.write('\nrender: ' + ' '.join(objects[n] for n in HOT) + '\n\n')
        mk.write('ALynx: ALynx.lnk')
        for obj in objects.values():
            mk.write(' ' + chr(92) + '\n    ' + obj)
        mk.write('\n\tslink NOICONS STRIPDEBUG WITH ALynx.lnk\n\n')
        for src in sources:
            obj = objects[Path(src).stem]
            mk.write(f'{obj}: {src} SCOPTIONS\n\tsc OBJECTNAME={obj} {src}\n\n')
    with (out / 'ALynx.lnk').open('w') as link:
        link.write('FROM LIB:c.o\n')
        for obj in objects.values():
            link.write(f'FROM {obj}\n')
        link.write('TO ALynx\nLIB LIB:scmieee.lib LIB:sc.lib LIB:amiga.lib\nBATCH\n')
    print(f'{len(objects)} browser objects, {len(HOT)} rendering objects')


def references(out):
    # These are standalone Amiga executables. They never enter ALynx.lnk.
    for opt in ('O2', 'Os'):
        name = 'Chunk' + opt
        subprocess.run(['m68k-amigaos-gcc', '-mcrt=clib2', '-m68000', '-std=c90',
                        '-' + opt, '-Iprobe', 'probe/ChunkTest.c', '-o', name],
                       cwd=out, check=True)
        subprocess.run(['m68k-amigaos-strip', name], cwd=out, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('work', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--references', action='store_true',
                        help='include two 68000 GCC builds of the isolated probe')
    args = parser.parse_args()
    generate(args.work, args.output)
    if args.references:
        references(args.output)
    seen = set()
    with zipfile.ZipFile(str(args.output) + '.zip', 'x', zipfile.ZIP_DEFLATED) as z:
        for path in sorted(args.output.rglob('*')):
            rel = path.relative_to(args.output)
            if len(path.name) > 30 or str(rel).lower() in seen:
                raise ValueError(f'AmigaDOS filename conflict: {rel}')
            seen.add(str(rel).lower())
            if path.is_file():
                z.write(path, 'ALynxSC/' + str(rel))


if __name__ == '__main__':
    main()
