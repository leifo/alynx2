/* Sequential file stream for known local fixtures. Count DOS calls here,
 * including the final EOF call. Never time a single Read inside this loop. */
int benchBufferKiB,benchLocalPos,benchOnly,benchComplete;
struct BenchIO benchIO;
static BPTR streamHandle;
static unsigned char streamData[32768];
static LONG streamAt,streamEnd;
static int streamDone,streamError;
int benchReading(void) { return streamHandle != 0; }
int benchStartRead(const char *path) {
 char nativeName[512],*separator;
 /* The clib2 build exposes /Volume/path here. Open needs Volume:path. */
 if(path[0]=='/') {
    if(strlen(path+1)>=sizeof(nativeName)) return 0;
    strcpy(nativeName,path+1);
    separator=strchr(nativeName,'/');
    if(!separator || separator==nativeName) return 0;
    *separator=':';
    path=nativeName;
 }
 if(streamHandle || (benchBufferKiB!=4 && benchBufferKiB!=16 && benchBufferKiB!=32)) return 0;
 streamDone=streamError=0;
 streamAt=streamEnd=0;
 streamHandle=Open((STRPTR)path,MODE_OLDFILE);
 return streamHandle!=0;
}
int benchReadBlock(char *dst,int want) {
 int used=0;
 LONG n;
 while(used<want && !streamDone) {
   if(streamAt==streamEnd) {
      streamAt=0;
      streamEnd=Read(streamHandle,streamData,(LONG)benchBufferKiB*1024L);
      benchIO.reads++;
      if(streamEnd<0) { streamError=1;return -1; }
      if(!streamEnd) { streamDone=1;break; }
      benchIO.bytes+=streamEnd;
   }
   n=streamEnd-streamAt;
   if(n>want-used) n=want-used;
   memcpy(dst+used,streamData+streamAt,n);
   used+=n; streamAt+=n;
 }
 if(used) benchIO.blocks++;
 return used;
}
int benchFinishRead(void) {
 int ok=streamHandle && Close(streamHandle);
 streamHandle=0;
 return ok && streamDone && !streamError;
}
ULONG benchHz,benchCost;
#include <devices/timer.h>
#ifdef __SASC
/* The classic NDK uses pragmas with the library base named explicitly. */
static struct Device *BenchTimerBase;
extern ULONG ReadEClock(struct EClockVal *);
#pragma libcall BenchTimerBase ReadEClock 3c 801
#else
#ifndef __PPC__
#ifdef __VBCC__
/* The 68k amiga.lib ReadEClock stub uses the standard base symbol. */
struct Device *TimerBase;
#define BenchTimerBase TimerBase
#else
#define TIMER_BASE_NAME BenchTimerBase
static struct Device *BenchTimerBase;
#endif
#else
struct Library *TimerBase;
#define BenchTimerBase TimerBase
#endif
#include <proto/timer.h>
#endif
/* No asynchronous requests. The device is used only via its direct vector. */
/* Avoid the pre/post NDK 3.2 timerequest spelling difference. */
static struct { struct IORequest tr_node; ULONG time[2]; } benchReq;
ULONG benchNow(void) {
 struct EClockVal v;
 ReadEClock(&v);
 return v.ev_lo;
}
static void clockStop(void) {
 if(BenchTimerBase) CloseDevice((struct IORequest *)&benchReq);
 BenchTimerBase=NULL;
}
static int clockStart(void) {
 struct EClockVal v;
 int i,j;
 ULONG a,x,d[17];
 benchReq.tr_node.io_Message.mn_Length=sizeof(benchReq);
 if(OpenDevice(TIMERNAME,UNIT_VBLANK,(struct IORequest *)&benchReq,0)) return 0;
 BenchTimerBase=(void *)benchReq.tr_node.io_Device;
 benchHz=ReadEClock(&v);
 if(!benchHz || benchHz>400000000UL) return 0;
 for(i=0;i<17;i++) {
   a=benchNow(); x=benchNow()-a;
   j=i;
   while(j>0 && d[j-1]>x) {d[j]=d[j-1];j--;}
   d[j]=x;
 }
 benchCost=d[8];
#ifndef __PPC__
 /* A fast 68k emulator may finish all pairs in one emulated tick.
  * Recheck outside the timed interval, before rejecting a frozen clock. */
 if(benchNow()==v.ev_lo) Delay(1);
#endif
 return benchNow()!=v.ev_lo;
}
/* Convert outside the measured interval. Unsigned subtraction tolerates
 * a rollover of the low word. A single pass must stay below 2^32 us. */
ULONG benchUs(ULONG ticks) {
 ULONG value=ticks/benchHz,rest=ticks%benchHz;
 int i;
 for(i=0;i<6;i++) {
    rest*=10;
    value=value*10+rest/benchHz;
    rest%=benchHz;
 }
 return value+(rest*2>=benchHz);
}
