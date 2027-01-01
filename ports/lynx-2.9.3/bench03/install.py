"""Install on already expanded, patched Lynx tree and its native Curses source."""
from pathlib import Path
import sys,shutil,subprocess,os
here=Path(__file__).resolve().parent
src,ui,inc,orig=map(Path,sys.argv[1:5])
target=sys.argv[5]
verify='verify' in sys.argv[6:]
engines = {"68000":"GCC16-INT", "68020":"GCC16-INT", "68060":"GCC16-INT",
           "SASC":"SASC658-68000-IEEE", "PPC":"GCC16-O2"}
engine = engines[target]
if target.startswith("68") and os.environ.get("BENCH_ARITHMETIC") == "float":
 engine = "GCC16-FLOAT"
if target == 'PPC':
 engine = os.environ.get('BENCH_PPC', engine)
 if engine not in ('GCC16-O2','GCC16-O2-LTO','GCC16-Os-LTO','Storm295-O1','vbcc-mix'):
  raise ValueError(engine)
if target == '68000' and 'vbcc' in sys.argv[6:]:
 engine = 'vbcc-mix-INT'
orig.mkdir(exist_ok=True,parents=True)
if engine == 'Storm295-O1':
 original = orig / 'HTString.c'
 formatter = src.parent / 'www/HTString.c'
 if not original.exists():
  shutil.copyfile(formatter, original)
 shutil.copyfile(original, formatter)
 subprocess.run([sys.executable, str(here / 'patch_ppc_formatter.py'),
                 str(src.parent)], check=True)
for f in ['bench.h','bench_os.inc','bench_io.inc','bench_loop.inc']:
 data=(here/f).read_bytes()
 if f=='bench.h':
  data=('#define BENCH_ENGINE "'+engine+'"\n#define BENCH_TARGET "'+target+'"\n'+('#define VERIFY_ONLY\n' if verify else '')).encode()+data
 if not (inc/f).exists() or (inc/f).read_bytes()!=data:(inc/f).write_bytes(data)
def patch(f,*rules,header=True):
 old=orig/f.name
 if not old.exists():shutil.copyfile(f,old)
 s=old.read_bytes().decode('latin1')
 for a,b in rules:
  assert a in s,(f,a)
  s=s.replace(a,b,1)
 if header:s='#include <bench.h>\n'+s
 if s!=f.read_bytes().decode('latin1'): f.write_bytes(s.encode('latin1'))
patch(src/'LYMain.c',('    read_rc(NULL);','    if (!benchRuns) read_rc(NULL);'),('    /*\n     * Just in case someone', '    if (benchArgs(&argc,&argv)<0) return 20;\n    /*\n     * Just in case someone'))
a='    if (NativeConsoleActive())\n        LYSetWarningDelay(NULL);\n\n    while (TRUE)'
patch(src/'LYMainLoop.c',('#include <native_loop.inc>','#include <native_loop.inc>\n#include <bench_loop.inc>'),(a,a.replace('    while','    if (benchRuns) return runBench();\n    while')))
patch(src/'LYUtils.c',('int HTCheckForInterrupt(void)\n{\n    int c;\n    int cmd;', 'int HTCheckForInterrupt(void)\n{\n    int c;\n    int cmd;\n    if (benchRuns) return FALSE;'),('char text_buff[MAX_LINE];','char text_buff[MAX_LINE];\n    if (benchRuns && (!text || strncmp(text,"Benchmarking",12))) return;'))
patch(src/'HTMarkdown.c',('int rc = md_html','unsigned long startMD = benchRuns ? benchNow() : 0;\n        int rc = md_html'),('if (rc || html.failed)', 'if (benchRuns) benchMD=benchNow()-startMD;\n        if (rc || html.failed)'))
patch(ui/'native_ui.c',
 ('    return OpenScreenTags(NULL, SA_DisplayID, mode, SA_Depth, depth,','''    if (benchRuns) return OpenScreenTags(NULL, SA_DisplayID, PAL_MONITOR_ID|HIRES_KEY,
              SA_Width, 640, SA_Height, 256, SA_Depth, 3,
              SA_Font, &browser_font, SA_Type, CUSTOMSCREEN,
              SA_Pens, pens, SA_ShowTitle, TRUE,
              SA_Title, "ALynx Benchmark 0.3  " BENCH_TARGET "    Esc - Abort", TAG_DONE);
    return OpenScreenTags(NULL, SA_DisplayID, mode, SA_Depth, depth,'''),
 ('    length = GetVar(LY_WARNING_DELAY_PREFS,','''    if (benchRuns && strcmp(terminal,"ansi")) {
        clone_workbench_mode = FALSE;
        own_mode = PAL_MONITOR_ID|HIRES_KEY;
        goto fixed_display;
    }
    length = GetVar(LY_WARNING_DELAY_PREFS,'''),
 ('    IntuitionBase = (struct IntuitionBase *)OpenLibrary','fixed_display:\n    IntuitionBase = (struct IntuitionBase *)OpenLibrary'),
 ('        if (type == NATIVE_WORKBENCH ||','        if (benchRuns || type == NATIVE_WORKBENCH ||'),
 ('    NativeAppIconOpen();','    if (!benchRuns) NativeAppIconOpen();'),
 ('void NativeClose(void)','void NativeClose(void)'))
p=ui/'native_ui.c'
p.write_bytes(p.read_bytes()+b'\n#include <bench_os.inc>\n')
if verify:
 patch(ui/'initscr.c',('    SetupANSISize();','    {COLS=77; LINES=28;}'),('if (!IsInteractive( ifh ))','if (0)'),('    ifh = (long) Input();','    ifh = 0;'),header=False)
elif (orig/'initscr.c').exists():shutil.copyfile(orig/'initscr.c',ui/'initscr.c')
patch(src/'GridText.c',('void HTuncache_current_document(void)', '''/* Drop the rendered documents and their source caches between tests.
 * Leave the empty list owned by Lynx. */
void benchDropCache(void)
{
    HText *t;
    ResetNumLinks();
    while (loaded_texts && !HTList_isEmpty(loaded_texts)) {
        t = (HText *) HTList_removeLastObject(loaded_texts);
        if (t) HText_free(t);
    }
    HTMainText = NULL;
    HTMainAnchor = NULL;
}

int benchHasLink(const char *suffix, int minLine, int maxLine)
{
    TextAnchor *a;
    int len = strlen(suffix);
    for (a=HTMainText->first_anchor; a; a=a->next) {
        HTAnchor *to;
        char *url;
        int n,ok;
        if (!a->show_anchor || !a->anchor || a->line_num<minLine ||
            a->line_num>=maxLine) continue;
        to=HTAnchor_followLink(a->anchor);
        if(!to) continue;
        url=HTAnchor_address(to);
        if(!url) continue;
        n=strlen(url);
        ok=(n>=len && !strcmp(url+n-len,suffix));
        FREE(url);
        if(ok) return 1;
    }
    return 0;
}

void HTuncache_current_document(void)'''))
www = src.parent / ('www' if target in ('SASC','PPC') or 'vbcc' in sys.argv[6:] else 'WWW/Library/Implementation')
# Keep the production reader outside a benchmark. Only the ftell arm
# deliberately uses libc's position query instead of the local counter.
patch(src/'HTAmigaGuide.c',
 ('    return in->pos;', """    if (benchRuns && in->fp) {
        benchIO.tell++;
        if (!benchLocalPos) {
            benchIO.ftell_calls++;
            return ftell(in->fp);
        }
    }
    return in->pos;"""),
 ('        if (fseek(in->fp, pos, SEEK_SET) != 0)', """        if (benchRuns) benchIO.seeks++;
        if (fseek(in->fp, pos, SEEK_SET) != 0)"""))
patch(www/'HTFile.c',
 ('    fp = fopen(localname, FOPEN_MODE(bin));','''    /* Only the four checked, uncompressed benchmark fixtures. */
    if (benchRuns && benchBufferKiB && !bin) {
        *statusp = HT_NOT_LOADED;
        if (benchStartRead(localname)) {
            *statusp = HTParseFile(format, format_out, anchor, NULL, sink);
            if (!benchFinishRead()) *statusp = HT_NOT_LOADED;
        }
        return TRUE;
    }
    fp = fopen(localname, FOPEN_MODE(bin));'''))
patch(www/'HTFormat.c',
 ('    if (fp == NULL) {\n\tresult = HT_LOADED;', '''    if (fp == NULL && !benchReading()) {
        result = HT_LOADED;'''),
 ('\tstatus = (int) fread(input_buffer,','''    if (!fp && benchReading()) {
        status = benchReadBlock(input_buffer, INPUT_BUFFER_SIZE);
        if (status <= 0) {
            rv = status < 0 ? -1 : HT_LOADED;
            break;
        }
    } else
        status = (int) fread(input_buffer,'''))
