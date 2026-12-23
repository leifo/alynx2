/*
 *
 * Module      : acurses.h
 *
 * Description : Header file for AMIGA CURSES package.
 *
 * Author      : Simon Raybould  (sie@fulcrum.bt.co.uk)
 *
 * Date        : 16th February 1990
 *
 *
 * $Header: WutzisSuperPladde:SAS/src/curses/src/RCS/acurses.h 1.13 1994/06/18 22:43:30 WWWutz Exp WWWutz $
 *
 * $Log: acurses.h $
 * Revision 1.13  1994/06/18  22:43:30  WWWutz
 * added externals for Ansi-Seqs
 *
 * Revision 1.12  1994/03/01  11:42:33  WWWutz
 * changed coord to UBYTE
 *
 * Revision 1.11  1994/03/01  11:40:44  WWWutz
 * header removed
 *
 * Revision 1.10  1994/01/26  02:10:08  WWWutz
 * added CursesDelay for debuggingpurposes
 *
 * Revision 1.9  1994/01/24  19:48:23  WWWutz
 * ANSIBUFSIZE blasted to 64 bytes
 *
 * Revision 1.8  92/06/10  23:43:32  sie
 * Added serial support.
 * 
 * Revision 1.7  92/01/25  23:51:51  sie
 * Define for TABSIZE.
 * 
 * Revision 1.6  91/12/28  22:43:00  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.5  91/12/28  14:02:45  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.4  91/12/26  14:52:31  sie
 * Removed Next & Prev from WinStat as a list is no longer required.
 * 
 * Revision 1.3  91/09/07  11:54:19  sie
 * V2.00 curses.
 * 
 * Revision 1.2  91/08/23  21:38:47  sie
 * Port to GNU C.
 * 
 * Revision 1.1  91/02/05  21:19:43  sie
 * Initial revision
 * 
 *
 */

#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <sys/types.h>
#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <devices/audio.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <stdlib.h>
#include <dos.h>
#include <proto/console.h>
#include <proto/dos.h>
#include <string.h>
#include "curses.h"
#include "version.h"

/* min() and max() are not part of c.lib */
#ifndef min
#define min(a,b) ((a)<(b)?(a):(b))
#endif
#ifndef max
#define max(a,b) ((a)>(b)?(a):(b))
#endif

  
#define SOUNDLENGTH     2	/* Number of bytes in the sound wave */
#define CAPSMASK     0x07	/* leftshift | rightshift | capslock */
#define SHIFTMASK    0x03	/* leftshift | rightshift */
#define MAXLINES      250	/* Maximum number of lines (PAL LACE) */
#define MAXCOLS       200	/* No overscan yet */
#define TABSIZE         8	/* distance between tab stops */
#define ANSIBUFSIZ     64	/* buffers for building ANSI sequences */
/*
 * Type of curses
 */

#define CUST_CURSES    0	/* Use custom screen (default) */
#define ANSI_CURSES    1	/* Use ANSI codes to work on serial lines */
#define AMMS_CURSES    2	/* Use AMMS codes to work on serial lines */

/*
 *    characters
 */
  
#define BS            0x08	/* Backspace */
#define CR            0x0d	/* Carriage return */
#define ESC           0x1b	/* Escape */
  
/*
 *    My Flags. These are global to all windows, not window specific.
 */

#define CFLAG_CURSOR    0001	/* T=Cursor on, F=Cursor off. */
#define CFLAG_CBREAK    0002	/* T=cbreak mode, F=nocbreak mode */
#define CFLAG_NLCR      0004	/* T=nl to cr mapping, F=no mapping */
#define CFLAG_ECHO      0010	/* T=Echo enabled, F=no echo */
#define CFLAG_INITSCR   0020	/* T=initscr has been called */
#define CFLAG_KEYPAD    0040	/* T=translate ANSI codes to special ints */

#define AMMS_SIGNAL		0500	/* Key emulated on Sigrec */

/*
 *    WINDOW flags, these are specific to each window.
 */

#define CWF_MOVED    0001	/* move() has been done on this window */

/*
 *    Buffer size for raw key events.
 */
#define RAWBUFSIZ    32

/*
 *    Scroll directions
 */
#define SCROLL_UP    1
#define SCROLL_DOWN  2

/*
 *    Simple implementation of wnoutrefresh() and doupdate()
 */

struct RefreshElement {
  WINDOW *WinPtr;
  struct RefreshElement *Next;
};


/*
 * Externals in _data.c
 */
extern unsigned char CursesFlags;
extern int CursesType;
extern unsigned char GetchNChars, GetchBufPos;
extern short CursorCol, CursorLine, LCursorLine, LCursorCol;
extern struct WindowState *HeadWindowList;
extern struct RefreshElement *HeadRefreshList;
extern struct RastPort *RPort;
extern struct ViewPort *VPort;
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct IOStdReq ioreq;
extern struct Screen *CursesScreen;
extern struct Window *CursesWindow;
extern int FontHeight, FontWidth, FontBase;
extern BPTR ifh;
extern long BaudRate;
extern int CursesDelay;
extern char CursesANSIColors[16];
extern char CursesResetColor[3]; // CUST,ANSI,AMMS
extern char *ENV_CURSESTYPE;
extern char *ENV_LINES;
extern char *ENV_COLS;
extern char *ENV_CURSESDELAY;

/* ANSI-SEQS */

extern char *ANSISEQ_RESET;
extern char *ANSISEQ_BOLD;
extern char *ANSISEQ_ULINE;
extern char *ANSISEQ_REVERS;
extern char *ANSISEQ_FGCOL;
extern char *ANSISEQ_HOME;
extern char *ANSISEQ_CLEAR;
extern char *ANSISEQ_MOVE;

/*
 * Prototypes.
 */
__regargs WINDOW *CreatWindow(int, int, int, int, WINDOW*);
__regargs long RawMode(BPTR afh);
__regargs long CanonMode(BPTR afh);
__regargs void DoEcho(WINDOW *, char);
__regargs int Scroll(WINDOW *, int, int, int);
__regargs void CleanExit(int);
__regargs void ZapCursor(void);
__regargs void DrawCursor(void);
__regargs void ToggleCursor(int, int);
__regargs void CleanUp(void);
#ifndef AMMSONLY
#include "native_ui.h"
extern int TextOriginX, TextOriginY;
extern UWORD NativeTextPen, NativeBackgroundPen, NativeSelectPen, NativeSelectTextPen;
extern UWORD NativeLinkPen, NativeEditPen, NativeEditTextPen;
int NativeShiftKey(UWORD code, UWORD qualifier);
int NativeWheelKey(UWORD code);
int NativeNumpadKey(UWORD code, UWORD qualifier);
int ResizeCursesGrid(int cols, int rows);
int NativeOpen(const char *terminal);
void NativeClose(void);
int NativeHasAction(void);
struct IntuiMessage *NativeGetMessage(void);
void NativeReplyMessage(struct IntuiMessage *message);
void NativeProcessMessage(struct IntuiMessage *message);
#endif
/* Prototypes for functions defined in _ansi.c */
__regargs void ANSIClear(void);
__regargs void ANSIMove(UBYTE line, UBYTE col);
__regargs void ANSIFlash(void);
__regargs void ANSIClearRect(UBYTE line, UBYTE col, UBYTE height, UBYTE width);


/* Prototypes for functions defined in _amms.c */
#include <mb/text.h>

__regargs BOOL InitAMMS(void);
__regargs long MBPrint(char *);			/* Ausgabe eines Textes */
__regargs long MBDoGet(char *);			/* Warten auf ein Zeichen */
__regargs long MBGetChar(char *, struct MB_Filter*);	/* Filtern eines Zeichens */
__regargs long MBSendChar(char);			/* Senden eines Zeichens */
__regargs char *MBGetUserName(void);		/* Pointer auf Usernamen */
__regargs UBYTE MBGetUserLines(void);		/* Anzahl Zeilen */
__regargs long MBSystem_WaitSig(long *);
__regargs int MBgetchsig(char);
__regargs void AMMSClear(void);
__regargs void AMMSMove(UBYTE, UBYTE);
__regargs void AMMSFlash(void);
__regargs void AMMSClearRect(UBYTE, UBYTE, UBYTE, UBYTE);
__regargs int MBprintf(char *fmt, ...);
__regargs char MBgetch(void);
__regargs void MBPutChar(char);
__regargs long MBSGetChar(char *c);
__regargs long MBStatus(void);
__regargs char *getlogin(void);
__regargs void setbaudrate(long);

