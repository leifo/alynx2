"""Enable batched 68k drawing in the staged WarpOS sources."""
from pathlib import Path
import os
import re
root=Path("ALynxSC12")
def edit(f,func):
    p=Path(f)
    s=p.read_text("latin1")
    t=func(s)
    assert t!=s
    p.write_text(t,"latin1")
def ui(s):
    a=s.index("        if (!display.styled_tried)")
    b=s.index("        if (rp->BitMap) {\n            ULONG fg",a)
    init=s[a:b]
    s=s[:a]+"        PrepareScratch();\n"+s[b:]
    pos=s.index("void NativeDrawText(")
    s=s[:pos]+"static void PrepareScratch(void)\n{\n    struct RastPort *rp = &display.styled;\n"+init+"}\n"+s[pos:]
    return s+'\n#include "paint.inc"\n'
def refresh(s):
    a=s.index("static void PrintCUST(")
    b=s.index("static void PrintANSI(",a)
    t=s[a:b].replace("unsigned long style;", "unsigned long style;\n        int fg=NativeTextPen, bg=NativeBackgroundPen;")
    for pen,name in [('A','fg'),('B','bg')]:
        t=re.sub('Set'+pen+r'Pen\(RPort, (.*?)\);',lambda m:name+' = '+m[1]+';',t,flags=re.S)
    t=t.replace("SetDrMd(RPort, JAM2);","").replace("NativeDrawText(","PaintSpan(fg, bg, ")
    assert 'SetAPen(' not in t and 'SetBPen(' not in t
    s=s[:a]+'#include "paint.h"\n'+t+s[b:]
    a=s.index("SetAPen(RPort, NativeBackgroundPen);")
    b=s.index("TextOriginX + WinPtr->_begx",a)
    s=s[:a]+'PaintClear(NativeBackgroundPen, '+s[b:]
    s=s.replace("if (CursesDelay) Delay(CursesDelay);","if (CursesDelay) { PaintFlush(); Delay(CursesDelay); }")
    s=s.replace("chkabort(); /* Check if INTR */","if (Line==0 || paint_direct || CursesType!=CUST_CURSES) chkabort();")
    s=s.replace('  DrawCursor();','  if (CursesType==CUST_CURSES) PaintEnd();\n  DrawCursor();')
    return s
def args(s):
    return s.replace('int main(int argc,char **argv){','''#include "paint.h"
int main(int argc,char **argv){
    int i, j=1, stats=0;
    if(argc==2 && !strcmp(argv[1],"-wosprobe")) return PaintProbe();
    if(argc<1) return 20;
    for(i=1;i<argc;i++) {
        if(!strcmp(argv[i],"-wosdirect")) paint_direct=1;
        else if(!strcmp(argv[i],"-wosstats")) stats=1;
        else argv[j++]=argv[i];
    }
    argc=j;
    argv[j]=NULL;
    if(stats) atexit(PaintReport);''')
edit(root/'ui/native_ui.c',ui)
edit(root/'ui/wrefresh.c',refresh)
edit('port/compat.c',args)
if os.environ['PROFILE'] == 'local':
    for f in ['src/LYMain.c','inc/alynx_version.h']:
        edit(root/f,lambda s:s.replace('ALynx 2 PPC Local','ALynx 2 PPC Local T2'))
else:
    edit('port/paint.inc', lambda s: s.replace('ALynx T2 ', 'ALynxPPC ').replace('WarpOS Test 2 ', 'ALynxPPC '))
