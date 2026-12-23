/* -*-C-*-
 *
 *
 * Filename : _data.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Internal data.
 *
 *
 * Revision History
 * ================
 *
 * $Log: _data.c $
 * Revision 1.11  1995/04/16  16:50:28  wwwutz
 * made CursesResetColor global
 *
 * Revision 1.10  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.9  1994/02/16  14:20:14  WWWutz
 * header removed
 *
 * Revision 1.8  1994/02/12  22:34:30  WWWutz
 * ifh removed for ammsonly
 *
 * Revision 1.7  1994/01/26  02:10:08  WWWutz
 * added CursesDelay for debuggingpurposes
 *
 * Revision 1.5  92/06/10  23:45:09  sie
 * Added serial support.
 * 
 * Revision 1.4  92/01/25  23:56:54  sie
 * added FontHeight and FontWidth.
 * 
 * Revision 1.3  91/12/30  11:52:48  sie
 * default DEPTH now 1.
 * 
 * Revision 1.2  91/12/28  22:46:17  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.1  91/09/07  11:52:52  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/_data.c 1.11 1995/04/16 16:50:28 wwwutz Exp wwwutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: _data.c $";
#endif

#include "acurses.h"

/*
 * Should initialise all of these to NULL to be certain that
 * CleanExit() will function correctly. Most compilers will do this
 * anyway, but better safe than GURUed.
 */

#ifndef AMMSONLY
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;

#ifdef __GNUC__
struct Device *ConsoleDevice = NULL;
#else
struct Library *ConsoleDevice = NULL;
#endif
struct IOStdReq ioreq;
struct Screen *CursesScreen = NULL;
struct Window *CursesWindow = NULL;

struct RastPort *RPort = NULL;
struct ViewPort *VPort = NULL;

BPTR ifh = 0;
#endif

BYTEBITS CursesFlags = CFLAG_ECHO | CFLAG_NLCR | CFLAG_CURSOR;
int CursesType = CUST_CURSES;	/* default to use graphics library */

short CursorCol = 0, CursorLine = 0, LCursorLine = -1, LCursorCol = -1;
struct WindowState *HeadWindowList = (struct WindowState *)NULL;
struct RefreshElement *HeadRefreshList=(struct RefreshElement *)NULL;

WINDOW *stdscr = (WINDOW *)NULL, *curscr = (WINDOW *)NULL;
int LINES=24, COLS=80, DEPTH=1;  /* Defaults */

#ifndef AMMSONLY
/* defaults for topaz 8  WWW_FIX Tue Jul  4 13:40:17 1995 */
int FontHeight=8, FontWidth=8, FontBase=6; 
#endif

long BaudRate=19200;
int CursesDelay=0;

/* ANSI-Farb-Mapping */

char CursesANSIColors[16] = {
	0,1,2,3,4,5,6,7,0,1,2,3,4,5,6,7
};

/* default-Reset-Farben (welche nach \033[0m dargestellt wird */

char CursesResetColor[3] = {
7, // CUST_CURSES
1, // ANSI_CURSES
7  // AMMS_CURSES
};

/* env behaviour settable by calling program */

char *ENV_CURSESTYPE = "";
char *ENV_CURSESDELAY = "";
char *ENV_LINES = "";
char *ENV_COLS = "";

/*
 *  Need to be global so that flushinp() can reset them !
 */
unsigned char GetchNChars=0, GetchBufPos=0;
