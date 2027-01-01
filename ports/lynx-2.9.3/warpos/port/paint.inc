/* Included in native_ui.c so both paths can share display.styled. */
#include "paint.h"
#define PAINT_LIMIT 1024
#define TEXT_LIMIT 16384
struct PaintCmd {
    long kind, fg, bg, style, x, y;
    unsigned long data, size;
};
struct PaintBuffer {
    void *gfx, *win, *scratch, *bitmap;
    long width, height, baseline, count;
    struct PaintCmd cmd[PAINT_LIMIT];
    char text[TEXT_LIMIT];
};
typedef char check_paint_layout[(sizeof(struct PaintCmd)==32 &&
    __offsetof(struct PaintBuffer,cmd)==32 &&
    __offsetof(struct PaintBuffer,text)==32800) ? 1 : -1];
extern char Paint68[];
extern void *PowerPCBase;
extern unsigned long PaintRun68K(void *, unsigned long *);
static struct PaintBuffer paint;
static int used;
int paint_direct;
static unsigned long flushes, spans, batches, records, directops, failures, peak;
static void DirectPaint(const struct PaintCmd *c)
{
    SetAPen(RPort,c->fg);
    if(c->kind==1) {
        SetDrMd(RPort,JAM2);
        RectFill(RPort,c->x,c->y,(long)c->data,(long)c->size);
    } else {
        SetBPen(RPort,c->bg);
        SetDrMd(RPort,JAM2);
        NativeDrawText(c->x,c->y,(const char *)c->data,c->size,c->style);
    }
    directops++;
}
static int PaintTransfer(void)
{
    unsigned long pp[36];
    memset(pp,0,sizeof(pp));
    pp[0]=(unsigned long)Paint68; /* PP_Code, PP_Offset=0 */
    pp[13]=(unsigned long)&paint; /* PP_Regs[8] -> A0 */
    pp[5]=paint.count;
    pp[6]=pp[13];
    PaintRun68K(PowerPCBase,pp);
    return pp[5]==0x414c5932UL;
}
int PaintProbe(void)
{
    int ok=PaintTransfer();
    printf("ALynx T2  PPC -> 68k -> PPC  %s\n",ok?"OK":"FAILED");
    return ok ? 0 : 20;
}
void PaintFlush(void)
{
    int i;
    if(!paint.count) return;
    if((unsigned long)paint.count>peak) peak=paint.count;
    paint.gfx=GfxBase;
    paint.win=RPort;
    paint.scratch=&display.styled;
    paint.bitmap=display.styled.BitMap;
    paint.width=FontWidth;
    paint.height=FontHeight;
    paint.baseline=FontBase;
    batches++;
    if(!PaintTransfer()) {
        /* No callback acknowledgement. Replay and stay on direct rendering. */
        failures++;
        paint_direct=1;
        for(i=0;i<paint.count;i++) DirectPaint(&paint.cmd[i]);
    }
    paint.count=0;
    used=0;
}
static void PaintQueue(struct PaintCmd *c)
{
    records++;
    if(paint.count>=PAINT_LIMIT ||
       (c->kind!=1 && c->size>TEXT_LIMIT-used)) PaintFlush();
    if(paint_direct || (c->kind!=1 && c->size>TEXT_LIMIT)) {
        DirectPaint(c);
        return;
    }
    if(c->kind!=1) {
        memcpy(paint.text+used,(const void *)c->data,c->size);
        c->data=(unsigned long)(paint.text+used);
        used+=c->size;
    }
    paint.cmd[paint.count++]=*c;
}
void PaintClear(int pen,int x,int y,int xmax,int ymax)
{
    struct PaintCmd c;
    c.kind=1; c.fg=pen; c.bg=c.style=0;
    c.x=x; c.y=y; c.data=xmax; c.size=ymax;
    PaintQueue(&c);
}
void PaintSpan(int fg,int bg,int x,int y,const char *s,int n,unsigned long style)
{
    struct PaintCmd c;
    int cells;
    if(n<=0) return;
    spans++;
    c.kind=0;
    if(!paint_direct && (style & (FSF_BOLD | FSF_ITALIC))) {
        PrepareScratch();
        if(display.styled.BitMap) c.kind=2;
        else style &= ~(FSF_BOLD | FSF_ITALIC);
    }
    c.fg=fg; c.bg=bg; c.style=style; c.y=y;
    while(n>0) {
        cells=c.kind==2 && n>STYLE_CELLS ? STYLE_CELLS : n;
        c.x=x; c.data=(unsigned long)s; c.size=cells;
        PaintQueue(&c);
        n-=cells; s+=cells; x+=cells*FontWidth;
    }
}
void PaintEnd(void)
{
    flushes++;
    PaintFlush();
}
void PaintReport(void)
{
    printf("\nWarpOS Test 2  renderer=%s  refresh=%lu  spans=%lu\n",
           paint_direct?"direct":"batch",flushes,spans);
    printf("records=%lu  Run68K batches=%lu  peak=%lu  direct records=%lu  failures=%lu\n",
           records,batches,peak,directops,failures);
}
