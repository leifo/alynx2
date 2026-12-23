#include "acurses.h"
#include <stdio.h>
#include <stdlib.h>
/* The separately distributed AMMS SDK is missing. Fail clearly if selected. */
BOOL InitAMMS(void) { fputs("ALynx: AMMS unavailable in GCC build\n", stderr); return FALSE; }
static void unavailable(void) { fputs("ALynx: AMMS unavailable\n", stderr); exit(30); }
void AMMSClear(void) { unavailable(); }
void AMMSMove(UBYTE line, UBYTE col) { unavailable(); }
void AMMSFlash(void) { unavailable(); }
void AMMSClearRect(UBYTE a, UBYTE b, UBYTE c, UBYTE d) { unavailable(); }
long MBPrint(char *s) { unavailable(); return -1; }
long MBDoGet(char *s) { unavailable(); return -1; }
long MBGetChar(char *s, struct MB_Filter *f) { unavailable(); return -1; }
long MBSendChar(char c) { unavailable(); return -1; }
char *MBGetUserName(void) { unavailable(); return NULL; }
UBYTE MBGetUserLines(void) { unavailable(); return 0; }
long MBSystem_WaitSig(long *s) { unavailable(); return -1; }
int MBgetchsig(char c) { unavailable(); return -1; }
int MBprintf(char *fmt, ...) { unavailable(); return -1; }
char MBgetch(void) { unavailable(); return 0; }
void MBPutChar(char c) { unavailable(); }
long MBSGetChar(char *c) { unavailable(); return -1; }
long MBStatus(void) { unavailable(); return -1; }
/* These AMMS formatting strings are referenced by shared legacy drawing code,
 * which is unreachable after InitAMMS fails. */
char *ANSISEQ_RESET = "#RESET#";
char *ANSISEQ_BOLD = "#FETT#";
char *ANSISEQ_ULINE = "#UNDERLINE#";
char *ANSISEQ_REVERS = "#INVERS#";
char *ANSISEQ_FGCOL = "#VFARBE %d#";
char *ANSISEQ_HOME = "#HOME#";
char *ANSISEQ_CLEAR = "#CLS#";
char *ANSISEQ_MOVE = "#SETPOS %d,%d#";
