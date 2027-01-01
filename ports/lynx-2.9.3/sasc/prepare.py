"""Generate a native SAS/C project from one completed Lynx 2.9.3 build."""
import argparse
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
PORT = HERE.parent
ROOT = PORT.parents[1]
WWW = Path('WWW/Library/Implementation')
HOT = ('SGML', 'HTML', 'GridText', 'UCAux', 'HTChunk')
# Compile-only checks. Keep optional network and platform backends out
# of these groups, even where an SDK-free configuration yields an empty file.
CORE = """LYHistory LYSearch LYForms LYList LYKeymap LYEditmap LYHash
    LYJump LYMap LYCharSets LYCharUtils UCAuto UCdomap TRSTable DefaultStyle
    LYStyle LYCurses LYPrettySrc LYShowInfo LYOptions LYCookie LYDownload
    LYPrint LYTraversal LYReadCFG LYrcFile LYClean LYexit LYmktime parsdate
    HTAlert HTInit LYWebSearch native_io LYMain""".split()
LIBWWW = """HTAnchor HTAtom HTList HTBTree HTAssoc HTString HTParse HTStyle
    HTPlain HTMLDTD HTMLGen HTMIME HTUU HTLex HTGroup HTRules HTAccess
    HTAABrow HTAAProt HTWSRC""".split()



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


def adapt(out, *, integer=False):
    inc, www, ui = out / 'inc', out / 'www', out / 'ui'
    cfg = inc / 'lynx_cfg.h'
    # Window geometry comes from Curses/Intuition, not Unix TTY ioctls.
    flags = """ALLOCA ALLOCA_H ATOLL CTERMID GETGROUPS GETPWUID GETUID
        INTTYPES_H LANGINFO_CODESET LONG_LONG LSTAT MKDTEMP POPEN PWD_H SETUID
        STDINT_H STRINGS_H SYSLOG_H SYS_FCNTL_H SYS_FILIO_H SYS_IOCTL_H SYS_WAIT_H
        TERMIOS_H SIZECHANGE
        TRUNCATE UNISTD_H UNSETENV USLEEP VASPRINTF WCHAR_H SYS_PARAM_H"""
    edit(cfg, ('/PROGDIR/', 'PROGDIR:'), ('"/PROGDIR"', '"PROGDIR:"'))
    with cfg.open('a') as f:
        f.write('\n/* Exclude clib2 feature probes for SAS/C. */\n')
        for flag in flags.split():
            f.write('#undef HAVE_' + flag + '\n')
        f.write('#undef USE_LOCALE_CHARSET\n')
        f.write('#ifdef __SASC\n#define intptr_t long\n#else\n#include <stdint.h>\n#endif\n')
        f.write('''#ifdef ALYNX_RENDER_ONLY
#undef TIME_WITH_SYS_TIME
#undef HAVE_SYS_TIME_H
#undef HAVE_SYS_TIMEB_H
#undef HAVE_GETTIMEOFDAY
#undef HAVE_FTIME
#undef ALYNX_AMISSL
#undef USE_OPENSSL_INCL
#undef USE_SSL
#endif
''')

    # SAS/C supplies off_t in stat.h, after the first declaration in HTUtils.
    edit(www / 'HTUtils.h', ('extern off_t LYatoll', '#include <sys/stat.h>\nextern off_t LYatoll'))
    # SAS/C 6.58 sees MIN as an implicit external function without sys/param.h.
    # Keep the byte count bounded by both buffers in both build profiles.
    edit(out / 'src/GridText.c',
         ('MIN(previous->size, previous->ink_size)',
          '(previous->size < previous->ink_size) ? previous->size : previous->ink_size'))
    if not integer:
        edit(out / 'src/GridText.c',
             ('\treturn tq;', '\treturn (double) tq;'))
    edit(out / 'src/LYStrings.h',
         ('    struct _HTList;', '#ifndef HTLIST_H\n    struct _HTList;\n#endif'))

    # NativeStartfile has a fixed capacity. SAS/C lacks C99 snprintf.
    edit(out / 'src/LYMain.c',
         ('snprintf(NativeStartfile, sizeof(NativeStartfile), "%s", startfile ? startfile : "");',
          'strncpy(NativeStartfile, startfile ? startfile : "", sizeof(NativeStartfile) - 1);\n'
          "    NativeStartfile[sizeof(NativeStartfile) - 1] = '\\0';"))

    # Use the actual curses header for UI sources and a BOOL wrapper for Lynx.
    (inc / 'amiga_tls.inc').unlink()  # HTTLS.c uses its local, adapted copy.
    shutil.copyfile(ui / 'curses.h', ui / 'acscreen.h')
    edit(inc / 'userdefs.h', ('#define TEMP_SPACE "/T/"', '#define TEMP_SPACE "T:"'))
    edit(out / 'src/LYUtils.c', ('StrAllocCopy(HomeDir, "/T");', 'StrAllocCopy(HomeDir, "T:");'))
    edit(inc / 'curses.h', ('#include_next <curses.h>', '#include <acscreen.h>'))
    edit(inc / 'native_compat.h', ('#include <strings.h>\n', ''),
         ('#include <unistd.h>\n', ''), ('#define UtilityBase __UtilityBase\n', ''),
         ('extern void __check_abort(void);\n#define chkabort __check_abort', ''))
    subprocess.run(['patch', '-p1', '--batch', '--fuzz=0', '-i', str(HERE / 'ui-c90.patch')],
                   cwd=ui, check=True)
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

    subprocess.run(['patch', '-p1', '--batch', '--fuzz=0', '-i', str(HERE / 'readers-c90.patch')],
                   cwd=out, check=True)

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
    # The five render objects do not use sockets. Keep all real BSD and TLS
    # declarations for the browser, without inventing dummy ABI definitions.
    edit(www / 'www_tcp.h',
         ('#define TCP_H\n', '''#define TCP_H
#ifdef ALYNX_RENDER_ONLY
#include <errno.h>
#define INCLUDES_DONE
#define TCP_INCLUDES_DONE
#endif
'''),
         ('#include <sys/param.h>', '#ifdef HAVE_SYS_PARAM_H\n#include <sys/param.h>\n#endif'),
         ('#ifdef SELECT\n#ifndef FD_SET', '#if defined(SELECT) && !defined(ALYNX_RENDER_ONLY)\n#ifndef FD_SET'),
         ('typedef union {\n    struct sockaddr_in soc_in;',
          '#ifndef ALYNX_RENDER_ONLY\ntypedef union {\n    struct sockaddr_in soc_in;'),
         ('#endif /* TCP_H */', '#include <sc_socket.h>\n#endif /* !ALYNX_RENDER_ONLY */\n#endif /* TCP_H */'))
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
    for name in ('SCOPTIONS', 'SMakefile', 'Markdown.lnk', 'README.md', 'results.md'):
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
    local_viewer(out, sources)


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
        paths = {Path(src).stem: src for src in sources}
        # Always rebuild this small test. SMake 6.58 can stop before running
        # SC if a previous bench/*.o has no usable AmigaDOS modification date.
        for target, names in (('render', HOT), ('core', CORE), ('libwww', LIBWWW)):
            mk.write(f'\n{target}:\n')
            for name in names:
                src = paths[name]
                obj = 'bench/' + name + '.o'
                mk.write(f'\tsc DEFINE ALYNX_RENDER_ONLY OBJECTNAME={obj} {src}\n')
        mk.write('\n')
        # These are regular browser objects. The UI needs NDK headers, but
        # does not depend on the TCP/IP, AmiSSL or XFD development kits.
        native = ('native_ui', 'native_appicon', 'native_clipboard')
        mk.write('intuition: ' + ' '.join(objects[n] for n in native) + '\n\n')
        mk.write('frontend: intuition curses\n\ncurses:')
        for name, src in paths.items():
            if src.startswith('ui/') and name not in native:
                mk.write(' ' + chr(92) + '\n    ' + objects[name])
        mk.write('\n\nALynx: ALynx.lnk')
        for obj in objects.values():
            mk.write(' ' + chr(92) + '\n    ' + obj)
        mk.write('\n\tslink NOICONS STRIPDEBUG WITH ALynx.lnk\n\n')
        for src in sources:
            obj = objects[Path(src).stem]
            deps = ('inc/native_compat.h ui/acurses.h ui/curses.h ui/native_ui.h'
                    if src.startswith('ui/') else 'inc/lynx_cfg.h www/HTUtils.h www/www_tcp.h')
            mk.write(f'{obj}: {src} SCOPTIONS {deps}\n'
                     f'\tsc OBJECTNAME={obj} {src}\n\n')
    (out / 'bench').mkdir()
    (out / 'bench/ReadMe').write_text('Compile-only rendering objects. Never link these into ALynx.\n')
    with (out / 'ALynx.lnk').open('w') as link:
        link.write('FROM LIB:c.o\n')
        for obj in objects.values():
            link.write(f'FROM {obj}\n')
        link.write('TO ALynx\nLIB LIB:scmieee.lib LIB:sc.lib LIB:amiga.lib\nBATCH\n')
    print(f'{len(objects)} browser objects, {len(HOT)} rendering objects')


def local_viewer(out, sources):
    """Build the local viewer in a private object directory, without SDKs."""
    subprocess.run(['patch', '-p1', '--batch', '--fuzz=0', '-i', str(HERE / 'local-viewer.patch')],
                   cwd=out, check=True)
    shutil.copyfile(HERE / 'Local.c', out / 'inc/Local.c')
    # Reuse the upstream URL parsing and number conversion even though the
    # HTTP and FTP transports themselves are excluded from this link.
    http = (out / 'www/HTTP.c').read_text()
    ftp = (out / 'www/HTFTP.c').read_text()
    end = http.index('\n', http.index('BOOL redirect_post_content ='))
    helpers = http[http.index('BOOLEAN reloading ='):end] + '\n'
    helpers += http[http.index('char *HTSkipToAt'):http.index("/*\n * Check if the user's options")]
    start = ftp.index('#ifndef HAVE_ATOLL\noff_t LYatoll')
    helpers += ftp[start:ftp.index('#endif', start) + 6] + '\n'
    (out / 'inc/LocalURL.inc').write_text(helpers)
    omitted = {'native_network', 'native_xfd', 'HTTCP', 'HTTLS', 'HTTP',
               'HTGopher', 'HTFTP', 'HTFinger', 'HTTelnet'}
    files = {Path(s).stem: s for s in sources if Path(s).stem not in omitted}
    if len(files) + len(omitted) != len(sources) or 'Local' in files:
        raise ValueError('Review the list of offline objects')
    files['Local'] = 'inc/Local.c'
    (out / 'offline').mkdir()
    (out / 'offline/ReadMe').write_text('Private ALynxLocal objects. Never use these for ALynx.\n')
    # Test the previously uncompiled modules before rebuilding the rest.
    known = set(HOT) | set(CORE) | set(LIBWWW) | {'HTAmigaGuide', 'HTAutoDoc', 'HTMarkdown'}
    new = [n for n, s in files.items() if n not in known and not s.startswith(('ui/', 'md4c/'))]
    # Exercise HTFormat first after the socket errors in Test 10.
    pivot = new.index('HTFormat')
    new = new[pivot:] + new[:pivot]
    order = new + [n for n in files if n not in new]
    with (out / 'SMakefile').open('a') as mk:
        mk.write('\nALynxLocal: Local.lnk')
        for n in order:
            mk.write(' ' + chr(92) + '\n    offline/' + n + '.o')
        mk.write('\n\tslink NOICONS STRIPDEBUG WITH Local.lnk\n\n')
        for n, src in files.items():
            mk.write(f'offline/{n}.o: {src} SCOPTIONS inc/lynx_cfg.h\n'
                     f'\tsc DEFINE ALYNX_LOCAL OBJECTNAME=offline/{n}.o {src}\n\n')
    # Optional AmigaDOS diagnostic after SMake stops. Never let a failed
    # compilation leave a partial object in the browser's link directory.
    with (out / 'CheckLocal').open('w') as script:
        script.write('FailAt 21\n')
        for n in order:
            src = files[n]
            script.write(f'If NOT EXISTS offline/{n}.o\n'
                         f'  Echo "Checking {src}"\n'
                         f'  sc DEFINE ALYNX_LOCAL OBJECTNAME=bench/CheckLocal.o {src}\n'
                         f'  If ERROR\n    Echo "FAILED {src}"\n  EndIf\nEndIf\n')
        script.write('Echo "CheckLocal finished. Compile only."\n')
    with (out / 'Local.lnk').open('w') as link:
        link.write('FROM LIB:c.o\n')
        for n in files:
            link.write(f'FROM offline/{n}.o\n')
        link.write('TO ALynxLocal\nLIB LIB:scmieee.lib LIB:sc.lib LIB:amiga.lib\nBATCH\n')
    print(f'{len(files)} local objects, {len(new)} early checks')


def references(out):
    # These are standalone Amiga executables. They never enter ALynx.lnk.
    for opt in ('O2', 'Os'):
        for prefix, flags in [('Chunk', []), ('Bench', ['-DALYNX_BENCH'])]:
            name = prefix + opt
            subprocess.run(['m68k-amigaos-gcc', '-mcrt=clib2', '-m68000', '-std=c90',
                            '-' + opt, *flags, '-Iprobe', 'probe/ChunkTest.c', '-o', name],
                           cwd=out, check=True)
            subprocess.run(['m68k-amigaos-strip', name], cwd=out, check=True)
    with (out / 'SMakefile').open('a') as mk:
        mk.write('compare: BenchSC\n')
        names = ['BenchSC', 'BenchO2', 'BenchOs']
        for i in range(3):
            for name in names[i:] + names[:i]:
                mk.write(f'\techo "{name}"\n\t{name}\n')


def starter_icons(starter):
    """Read only the four SAS/C project icons and their parent drawer."""
    def read(name, kind):
        if starter.is_dir():
            data = (starter / name if name else Path(str(starter) + '.info')).read_bytes()
        else:
            member = 'starter_project/' + name if name else 'starter_project.info'
            data = subprocess.check_output(['lha', 'pq', str(starter.resolve()), member])
        # OS 2/3 classic DiskObject, followed by NewWindow for drawers.
        if len(data) < 86 or data[:4] != b'\xe3\x10\x00\x01' or data[48] != kind:
            raise ValueError(f'Invalid Workbench icon: {name or starter}')
        return bytearray(data)

    drawer = read('', 2)
    if not any(drawer[66:70]):
        raise ValueError('Missing Workbench drawer data')
    struct.pack_into('>hh', drawer, 82, 360, 123)  # NewWindow width and height
    icons = {}
    for name, tool, x, y in (('Build', 'smake', 32, 6), ('SCoptions', 'scopts', 139, 6),
                             ('Edit', 'se', 32, 53), ('Find', 'smfind', 139, 53)):
        data = read(name + '.info', 4)
        # Keep the original images. Reject other default tools or extra ToolTypes.
        if not data.lower().endswith(b'sc:c/' + tool.encode() + b'\0\0\0\0\x04'):
            raise ValueError('Unexpected SAS/C starter icon: ' + name)
        struct.pack_into('>ii', data, 58, x, y)  # do_CurrentX and do_CurrentY
        if name == 'Build':
            struct.pack_into('>I', data, 74, 262144)  # do_StackSize
        icons[('SCOPTIONS' if name == 'SCoptions' else name) + '.info'] = data
    return drawer, icons


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('work', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--references', action='store_true',
                        help='include 68000 GCC references for the short probe and longer comparison')
    parser.add_argument('--starter-project', type=Path,
                        help='add Workbench icons from your starter_project.lha or extracted drawer')
    parser.add_argument('--benchmark-kit', type=Path,
                        help='add Bench 0.3 with the fixed inputs from a local 0.2 drawer')
    args = parser.parse_args()
    if (args.work / 'ALynx/BUILD.txt').is_file():
        build = (args.work / 'ALynx/BUILD.txt').read_text()
        if ', integer,' in build or 'ALynx Bench' in build:
            parser.error('SAS/C needs a clean ALYNX_INTEGER=0 ALYNX_BENCH=0 staging build')
    drawer = args.output.resolve().name
    drawer_info = Path(str(args.output) + '.info')
    if len(drawer) > 25 or ':' in drawer:
        parser.error(f'Invalid AmigaDOS drawer name: {drawer}')
    if drawer_info.exists():
        parser.error(f'Drawer icon already exists: {drawer_info}')
    wb = HERE / 'workbench'
    if args.starter_project:
        icon, tools = starter_icons(args.starter_project)
    else:
        icon = (wb / 'Project.info').read_bytes()
        tools = {}
    generate(args.work, args.output)
    if not args.benchmark_kit and (args.output / 'BUILD.txt').is_file():
        # Keep the revision and date, replace the staging compiler profile.
        info = args.output / 'BUILD.txt'
        lines = info.read_text().splitlines()[:2]
        info.write_text('\n'.join(lines + [
            'SAS/C 6.58 Workbench project for ALynxLocal, 68000, MATH=IEEE',
            'Run Setup-SASC and Build on AmigaOS or use smake local.', '']))
    with drawer_info.open('xb') as f:
        f.write(icon)
    for name, data in tools.items():
        (args.output / name).write_bytes(data)
    for name in ('RunLocal', 'ReadMe', 'Setup-SASC'):
        if name == 'Setup-SASC' and args.starter_project:
            continue
        for suffix in ('', '.info'):
            shutil.copyfile(wb / (name + suffix), args.output / (name + suffix))
    shutil.copyfile(HERE / 'SCOPTIONS', args.output / 'SCOPTIONS.saved')
    if args.benchmark_kit:
        out = args.output.resolve()
        bench = PORT / 'bench03'
        subprocess.run([sys.executable, bench / 'fixtures.py', args.benchmark_kit, out], check=True)
        with tempfile.TemporaryDirectory() as original:
            subprocess.run([sys.executable, bench / 'install.py', out / 'src', out / 'ui',
                            out / 'inc', original, 'SASC'], check=True)
        for script, option in [('QuickSC', '-benchquick'), ('RunSC', '-benchmark')]:
            (out / script).write_text('FailAt 5\nStack 262144\nALynxLocal ' + option + '\n')
        with (out / 'ReadMe').open('a') as f:
            f.write("""
Bench 0.3 / SAS/C 6.58 / 68000 / MATH=IEEE
  Use a fresh drawer and the supplied SCOPTIONS for the reference run.
  After Build, open a Shell here. Execute QuickSC for a single pass,
  then Execute RunSC for five. Keep each RAM:ALynx03-SASC-*.csv file
  before rebooting. Esc cancels. Leave the screen in front.
  The older smake compare test only measures HTChunk.
""")
        (out / 'BUILD.txt').write_text('Bench 0.3 SAS/C project, build ALynxLocal locally.\n')
    if args.references:
        references(args.output)
    seen = set()
    with zipfile.ZipFile(str(args.output) + '.zip', 'x', zipfile.ZIP_DEFLATED) as z:
        z.write(drawer_info, drawer + '.info')
        for path in sorted(args.output.rglob('*')):
            rel = path.relative_to(args.output)
            if len(path.name) > 30 or str(rel).lower() in seen:
                raise ValueError(f'AmigaDOS filename conflict: {rel}')
            seen.add(str(rel).lower())
            if path.is_file():
                z.write(path, drawer + '/' + str(rel))


if __name__ == '__main__':
    main()
