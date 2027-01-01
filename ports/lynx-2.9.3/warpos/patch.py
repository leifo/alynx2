from datetime import datetime, timezone
import os
from pathlib import Path
p=Path("ALynxSC12/ui/native_ui.c")
s=p.read_text("latin1")
s=s[:s.index('/* ASL passes')] + s[s.index('static struct Screen *open_own_screen_depth'):];s=s.replace("    struct Hook mode_filter;\n","").replace("    memset(&mode_filter, 0, sizeof(mode_filter));\n    mode_filter.h_Entry = (HOOKFUNC)filter_screen_mode;\n","").replace("        only_8bit_modes ? ASLSM_FilterFunc : TAG_IGNORE, &mode_filter,\n","").replace("    if (accepted)\n        mode = requester->sm_DisplayID;", """    if (accepted) {
        mode = requester->sm_DisplayID;
        if (only_8bit_modes && (!screen_mode_depth(mode) || screen_mode_depth(mode)>MAX_INDEXED_DEPTH)) {
            FreeAslRequest(requester);
            return -1;
        }
    }""")
p.write_text(s,'latin1')
p=Path("ALynxSC12/src/LYMain.c")
p.write_bytes(p.read_bytes().replace(b'int main(int argc,',b'int browser_main(int argc,'))
p=Path("ALynxSC12/ui/wsetsignal.c")
p.write_bytes(p.read_bytes().replace(b'UBYTE sig;',b'LONG sig;'))
p=Path("ALynxSC12/inc/alynx_version.h")
p.write_bytes(p.read_bytes().replace(b'"ALynx 2"',b'"ALynx 2 PPC Local"').replace(b'"ALynx " ALYNX_VERSION',b'"ALynxPPC " ALYNX_VERSION'))
p=Path("ALynxSC12/inc/native_io.c")
p.write_bytes(p.read_bytes().replace(b'APTR old = process->pr_WindowPtr;',b'APTR old;').replace(b'    process->pr_WindowPtr = (APTR)-1;',b'    if (!process || process->pr_Task.tc_Node.ln_Type != NT_PROCESS) return 0;\n    old = process->pr_WindowPtr;\n    process->pr_WindowPtr = (APTR)-1;'))
def fix(file,old,new):
 p=Path('ALynxSC12')/file
 s=p.read_text('latin1')
 assert old in s,old
 p.write_text(s.replace(old,new),'latin1')
fix('inc/alynx_version.h','"ALynxPPC "', '"ALynxLocalPPC "')
built = datetime.fromtimestamp(int(os.environ['SOURCE_DATE_EPOCH']), timezone.utc)
fix('inc/alynx_build.h', '@AMIGA_DATE@', built.strftime('%d.%m.%Y'))
fix('inc/alynx_build.h', '@ISO_DATE@', built.date().isoformat())
fix('inc/alynx_build.h', '@COMMIT@', os.environ['BUILD_COMMIT'])
fix('inc/alynx_build.h', '@BRANCH@', os.environ.get('BUILD_BRANCH', 'unknown'))
fix('ui/native_ui.c','Native build for AmigaOS 3.0 (68000+)','AmigaOS 3 / WarpOS - StormGCC 2.95.2')
fix('ui/native_ui.c','Intuition UI, bsdsocket.library, HTTPS via AmiSSL (020+)','PowerPC 604 - local documents only')
fix('src/LYMain.c','AmigaOS 3; m68k','AmigaOS 3; WarpOS; PowerPC')
# The vbcc runtime matches the '.' in formats such as "%.67s" against the
# decimal point of the current locale. With "," from locale.library, printf
# misreads the format, overruns its buffer and Lynx runs out of memory.
# Its setlocale() also keeps pointers into the Locale it has already closed.
# Stay in the "C" locale. Lynx handles character sets itself.
fix('src/LYMain.c','    setlocale(LC_ALL, "");\n','')
fix('src/LYMain.c','ALynx 2 / %s Version','ALynx 2 PPC Local / %s Version')
fix('ui/amms-disabled.c','SAS/C build','WarpOS build')
