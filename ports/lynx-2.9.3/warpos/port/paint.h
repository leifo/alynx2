#ifndef ALYNX_PAINT
#define ALYNX_PAINT
extern int paint_direct;
void PaintSpan(int,int,int,int,const char *,int,unsigned long);
void PaintClear(int,int,int,int,int);
void PaintFlush(void);
void PaintEnd(void);
int PaintProbe(void);
void PaintReport(void);
#endif
