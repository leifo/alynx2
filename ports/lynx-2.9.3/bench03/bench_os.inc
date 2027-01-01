/* Included in native_ui.c. File names here use AmigaDOS syntax. */
#include <proto/dos.h>
#include <proto/exec.h>
#include <string.h>
int benchRuns;
char benchOut[400], benchDir[64];
static BPTR resultFile;
static int copied, ownDir;
static struct { const char *file; ULONG bytes, crc; } fixtures[] = {
 {"UserGuide.html",211546,0x725f1f41UL},{"ALynx.guide",18884,0xc7a3ffa9UL},
 {"Changes293.txt",608347,0x979b1f5fUL},{"CommonMark.md",205025,0xb6563fc5UL},
 {"Warp3D.doc",149538,0x302a136eUL}
};
const char *benchFile(int i) {return fixtures[i].file;}
ULONG benchCrc(int i) {return fixtures[i].crc;}
ULONG benchLength(int i) {return fixtures[i].bytes;}
#if defined(__SASC) && !defined(__PPC__)
/* The classic SAS/C proto header may omit SysBase. On AmigaOS 68k
 * address 4 holds the ExecBase pointer, independent of the C startup. */
#include <exec/execbase.h>
#define BENCH_EXEC_BASE (*(struct ExecBase * volatile *)4UL)
#else
#define BENCH_EXEC_BASE SysBase
#endif
ULONG benchCpu(void) {return BENCH_EXEC_BASE->AttnFlags;}
ULONG benchOS(void) {return BENCH_EXEC_BASE->LibNode.lib_Version;}
#undef BENCH_EXEC_BASE
ULONG benchBatches(void) {
#ifdef __PPC__
 return batches;
#else
 return 0;
#endif
}
ULONG benchFailures(void) {
#ifdef __PPC__
 return failures + paint_direct;
#else
 return 0;
#endif
}
#include <bench_io.inc>
int benchPoll(void) {
 int aborting=0;
#ifndef VERIFY_ONLY
 struct IntuiMessage *msg;
 while ((msg=GT_GetIMsg(CursesWindow->UserPort))!=NULL) {
    if(msg->Class==IDCMP_CLOSEWINDOW ||
       (msg->Class==IDCMP_RAWKEY && msg->Code==0x45) ||
       (msg->Class==IDCMP_VANILLAKEY && msg->Code==27)) aborting=1;
    GT_ReplyIMsg(msg);
 }
#endif
 return aborting;
}
int benchArgs(int *ac, char ***av) {
 static char cfg[]="-cfg=PROGDIR:lynx.cfg", screen[]=
#ifdef VERIFY_ONLY
 "-term=ansi";
#else
 "-term=screen";
#endif
 static char start[]="PROGDIR:Docs/UserGuide.html", cache[]="-cache=8";
 static char *args[]={NULL, cfg,screen,cache,start,NULL};
 char **a=*av;
 int i;
 for(i=1;i<*ac;i++) {
   if(!stricmp(a[i],"-benchbuf")) {
     if(++i>=*ac) return -1;
     benchOnly=!strcmp(a[i],"4")?4:!strcmp(a[i],"16")?16:!strcmp(a[i],"32")?32:0;
     if(!benchOnly) return -1;
     continue;
   }
   if(!stricmp(a[i],"-benchquick")) {benchRuns=1;continue;}
   if(!stricmp(a[i],"-benchmark")) {
     if(!benchRuns) benchRuns=5;
     if(i+1<*ac && a[i+1][0]!='-') {
       if(strlen(a[++i])>=sizeof(benchOut)) return -1;
       strcpy(benchOut,a[i]);
     }
   }
 }
 if(!benchRuns) return benchOnly?-1:0;
#ifdef __PPC__
 if(paint_direct) return -1;
#endif
 args[0]=a[0]; *ac=5; *av=args;
 return 1;
}
static int copyDoc(int idx) {
 static unsigned char buf[16384];
 static ULONG table[256];
 char from[90],to[100];
 BPTR in,out;
 LONG n=0;
 ULONG i,j,c,crc=~0UL,total=0;
 int ok;
 for(i=0;i<256;i++){
   c=i; for(j=0;j<8;j++) c=(c>>1)^((c&1)?0xedb88320UL:0); table[i]=c;
 }
 sprintf(from,"PROGDIR:Docs/%s",benchFile(idx));
 sprintf(to,"%s/%s",benchDir,benchFile(idx));
 in=Open(from,MODE_OLDFILE); if(!in) return 0;
 out=Open(to,MODE_NEWFILE);
 if(!out) {Close(in);return 0;}
 copied++;
 while((n=Read(in,buf,sizeof(buf)))>0){
   if(Write(out,buf,n)!=n) break;
   total+=n;
   for(i=0;i<(ULONG)n;i++) crc=(crc>>8)^table[(crc^buf[i])&255];
 }
 ok=Close(out)!=0; Close(in);
 return ok && !n && total==benchLength(idx) && (~crc)==benchCrc(idx);
}
static int availableName(const char *s) {
 BPTR l=Lock((STRPTR)s,ACCESS_READ);
 if(l) {UnLock(l);return 0;}
 return IoErr()==ERROR_OBJECT_NOT_FOUND;
}
int benchEnd(void) {
 char name[100]; int ok=1;
 clockStop();
 if(benchReading()) benchFinishRead();
 if(resultFile) {
   if(!Close(resultFile)) {ok=0;benchComplete=0;}
   if(!benchComplete && !DeleteFile(benchOut)) ok=0;
 }
 resultFile=0;
 while(copied>0) {
   sprintf(name,"%s/%s",benchDir,benchFile(--copied));
   if(!DeleteFile(name)) ok=0;
 }
 if(ownDir && !DeleteFile(benchDir)) ok=0;
 ownDir=0;
 return ok;
}
int benchSetup(void) {
 ULONG token;
 BPTR dir;
 int i;
#ifndef VERIFY_ONLY
 if(!NativeConsoleActive() || !CursesScreen || CursesScreen->Width!=640 ||
    CursesScreen->Height!=256 || CursesScreen->RastPort.BitMap->Depth!=3 ||
    FontWidth!=8 || FontHeight!=8 || GetVPModeID(&CursesScreen->ViewPort)!=(PAL_MONITOR_ID|HIRES_KEY)) return 0;
#endif
 if(!clockStart()) {printf("ReadEClock unavailable.\n");return 0;}
 token=benchNow()^(ULONG)FindTask(NULL);
 for(i=0;i<100;i++,token++) {
    sprintf(benchDir,"RAM:ALynxBench-%08lx",token);
    dir=CreateDir(benchDir);
    if(dir) break;
    if(IoErr()!=ERROR_OBJECT_EXISTS) return 0;
 }
 if(!dir) return 0;
 UnLock(dir); ownDir=1;
 for(i=0;i<5;i++) if(!copyDoc(i)) {
    printf("Benchmark: missing, changed or unreadable %s\n",benchFile(i));
    return 0;
 }
 if(!*benchOut) {
   for(i=0;i<100;i++) {
     sprintf(benchOut,"RAM:ALynx03-%s-%d-%08lx.csv",BENCH_TARGET,benchRuns,token+i);
     if(availableName(benchOut)) break;
   }
 }
 if(!availableName(benchOut)) return 0;
 resultFile=Open(benchOut,MODE_NEWFILE);
 return resultFile!=0;
}
int benchWrite(const char *s) {
 LONG n=strlen(s);

 return resultFile && Write(resultFile,(void *)s,n)==n;
}
