/* -*-C-*-
 *
 *
 * Filename : initscr.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Initialise curses.
 *
 * Revision History
 * ================
 *
 * $Log: initscr.c $
 * Revision 1.14  1995/05/09  18:09:52  wwwutz
 * fixed interactive redirection on ANSI
 *
 * Revision 1.13  1995/04/10  14:45:25  wwwutz
 * default-startup ANSI
 * also read env-"columns" (csh)
 *
 * Revision 1.12  1994/05/25  23:38:18  WWWutz
 * removed getenv(), user GetVar() instead
 *
 * Revision 1.11  1994/02/28  15:42:45  WWWutz
 * cleaned source
 *
 * Revision 1.10  1994/02/28  15:29:28  WWWutz
 * header removed
 *
 * Revision 1.9  1994/02/12  22:34:16  WWWutz
 * fprintf's removed
 *
 * Revision 1.8  1994/02/10  09:56:08  WWWutz
 * colors fixed to ansi-standard
 *
 * Revision 1.7  1994/01/26  02:10:08  WWWutz
 * added CursesDelay for debuggingpurposes
 *
 * Revision 1.6  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.5  1993/12/17  17:30:54  WWWutz
 * *** empty log message ***
 *
 * Revision 1.4  1993/12/16  20:15:57  WWWutz
 * *** empty log message ***
 *
 *
 * Revision 1.4  92/06/10  23:44:41  sie
 * Added serial support.
 * 
 * Revision 1.3  92/01/25  23:54:31  sie
 * Now uses fontheight and fontwidth.
 * Different algorithm for working out LINES and COLS.
 * 
 * Revision 1.2  91/12/30  10:31:03  sie
 * Removed LRLine and LRATTRS.
 * The speed increase caused by them was too insignificant.
 * 
 * Revision 1.1  91/09/07  11:43:35  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/initscr.c 1.14 1995/05/09 18:09:52 wwwutz Exp wwwutz $";
*/

#include <fcntl.h>
#include <ctype.h>
#include <devices/conunit.h>
#include <dos/dosextens.h>
#include "acurses.h"

#ifdef AMMSONLY
char cursesversionstring[] = VSTRING" AMMS";
#else
char cursesversionstring[] = VSTRING;
#endif

#ifndef AMMSONLY

static int ReadANSISizeOverride(const char *name, int maximum)
{
    char value[64];
    char *end;
    LONG length;
    long size;

    length = GetVar(name, value, sizeof(value), 0);
    if (length <= 0 || length >= (LONG)sizeof(value) - 1)
        return 0;
    size = strtol(value, &end, 10);
    if (end == value || size <= 0 || size > maximum)
        return 0;
    while (isspace((unsigned char)*end))
        ++end;
    return *end == '\0' ? (int)size : 0;
}

/* Query the actual output console, even when another window has focus.
 * CON:/RAW: return a Window and I/O request via ACTION_DISK_INFO.
 * AUX: and other handlers can decline the query or return no Window. */
static void ProbeANSISize(int *cols, int *rows)
{
    BPTR output = Output();
    const struct FileHandle *handle;
    struct InfoData *info;
    const struct IOStdReq *request;
    const struct ConUnit *unit;
    int width, height;

    if (!output || !IsInteractive(output))
        return;
    handle = (const struct FileHandle *)BADDR(output);
    if (!handle->fh_Type)
        return;

    /* DOS requires the InfoData pointer to be longword-aligned (a BPTR). */
    info = AllocMem(sizeof(*info), MEMF_PUBLIC | MEMF_CLEAR);
    if (!info)
        return;
    if (DoPkt(handle->fh_Type, ACTION_DISK_INFO, (ULONG)info >> 2, 0, 0, 0, 0)
        && info->id_VolumeNode && info->id_InUse) {
        request = (const struct IOStdReq *)info->id_InUse;
        unit = (const struct ConUnit *)request->io_Unit;
        if (unit) {
            /* The console stores zero-based coordinates, not counts. */
            width = unit->cu_XMax + 1;
            height = unit->cu_YMax + 1;
            if (!*cols && width > 0)
                *cols = width > MAXCOLS ? MAXCOLS : width;
            if (!*rows && height > 0)
                *rows = height > MAXLINES ? MAXLINES : height;
        }
    }
    FreeMem(info, sizeof(*info));
}

static void GetANSISize(int *width, int *height)
{
    int cols = ReadANSISizeOverride("COLS", MAXCOLS);
    int rows = ReadANSISizeOverride("LINES", MAXLINES);

    if (!cols)
        cols = ReadANSISizeOverride("columns", MAXCOLS);
    if (!cols || !rows)
        ProbeANSISize(&cols, &rows);
    if (cols)
        *width = cols;
    if (rows)
        *height = rows;
}

static int UsableANSISize(int cols, int rows)
{
    /* Form controls reserve ten columns. Novice mode reserves four rows. */
    return cols >= 12 && rows >= 5;
}

static void SetupANSISize(void)
{
    GetANSISize(&COLS, &LINES);
    if (!UsableANSISize(COLS, LINES)) {
        fprintf(stderr, "%s: Console is too small. Enlarge it and retry.\n",
                cursesversionstring);
        CleanExit(10);
    }
}

__regargs int AnsiConsoleActive(void)
{
    return CursesType == ANSI_CURSES;
}

/* Return whether the size changed, or -1 if it cannot be used. */
__regargs int AnsiRefit(int fit_width, int *width_held)
{
    int cols = COLS, rows = LINES;
    *width_held = 0;
    GetANSISize(&cols, &rows);
    if (!UsableANSISize(cols, rows))
        return -1;
    *width_held = !fit_width && cols != COLS;
    if (*width_held)
        cols = COLS;
    return ResizeCursesGrid(cols, rows);
}

int ResizeCursesGrid(int cols, int rows)
{
    WINDOW *new_std, *new_cur;
    if (cols == COLS && rows == LINES)
        return 0;

    /* CreatWindow checks sizes against the current console dimensions. */
    {
        int old_cols = COLS, old_rows = LINES;
        COLS = cols;
        LINES = rows;
        new_std = CreatWindow(rows, cols, 0, 0, NULL);
        new_cur = new_std ? CreatWindow(rows, cols, 0, 0, NULL) : NULL;
        COLS = old_cols;
        LINES = old_rows;
    }
    if (!new_cur) {
        if (new_std)
            delwin(new_std);
        return -1;
    }
    if (HeadRefreshList)
        doupdate();
    new_std->_attrs = stdscr->_attrs;
    new_std->_attrs_save = stdscr->_attrs_save;
    new_std->_scroll = stdscr->_scroll;
    new_std->_nodelay = stdscr->_nodelay;
    new_std->SigBit = stdscr->SigBit;
    delwin(stdscr);
    delwin(curscr);
    stdscr = new_std;
    curscr = new_cur;
    COLS = cols;
    LINES = rows;
    wclear(curscr);
    return 1;
}


#endif

int
BreakHandler(void)
{
  endwin();			/* tidy up */
#ifndef AMMSONLY
  fprintf(stderr, "%s: exiting after receiving interrupt signal\n",cursesversionstring);
#endif
  CleanExit(20);
  return 0;
}

#ifdef __GNUC__
static void gcc_break_handler(int sig) { (void)sig; BreakHandler(); }
#endif

__regargs
initscr(void)
{
  int  BreakHandler();
  char VarBuf[160];
  int Tmp;
  
  /*
   *  It would be devestating if someone called initscr() twice
   *  so make subsequent calls fail.
   */
  if(CursesFlags & CFLAG_INITSCR)
    return ERR;
  
  CursesFlags |= CFLAG_INITSCR;
  
#ifdef AMMSONLY
  CursesType = AMMS_CURSES;
#else
  CursesType = ANSI_CURSES;
  VarBuf[0] = '\0';
  if (*ENV_CURSESTYPE) {
    strncpy(VarBuf, ENV_CURSESTYPE, sizeof(VarBuf) - 1);
    VarBuf[sizeof(VarBuf) - 1] = '\0';
  } else if (GetVar("CURSESTYPE", VarBuf, sizeof(VarBuf), 0) < 0) {
    VarBuf[0] = '\0';
  }
  if (!stricmp(VarBuf, "amms")) {
    CursesType = AMMS_CURSES;
  } else if (NativeOpen(VarBuf) < 0) {
    fprintf(stderr, "%s: Cannot open the requested Intuition display. Try -term=ansi.\n",
            cursesversionstring);
    CleanExit(10);
  }

  if(CursesType == ANSI_CURSES)
    SetupANSISize();
#endif
  
  #ifdef __GNUC__
  if(signal(SIGINT, gcc_break_handler) == SIG_ERR) {
#else
  if(onbreak(BreakHandler)) {
#endif
#ifndef AMMSONLY 
    fprintf(stderr, "%s: No break-handler.\n",cursesversionstring);
#endif
    CleanExit(10);
  }

#ifndef AMMSONLY
  if(CursesType == ANSI_CURSES) {
    ifh = (long) Input();
    if (!IsInteractive( ifh )) {
	fprintf(stderr, "%s: No Inputstream.\n",cursesversionstring);
	CleanExit(10);
    }
    if(CursesFlags & CFLAG_CBREAK)
      RawMode(ifh);
	/* don't scroll! WWW_FIX Wed Jul  5 16:12:53 1995 */
	write(1,"\033[>1l",5);
  }
#endif

  if((GetVar("CURSESDELAY",VarBuf,sizeof(VarBuf),0))!=-1) {
    Tmp = atoi(VarBuf);
    if(Tmp>0 && Tmp<=50)
      CursesDelay = Tmp;
  }

  if(CursesType == AMMS_CURSES) {
	if (!InitAMMS()) {
		CleanExit(10);
	}
	COLS = 80;
	LINES = MBGetUserLines();
  }
  /* Create stdscr and curscr */
  stdscr = CreatWindow(LINES, COLS, 0, 0, NULL);
  curscr = CreatWindow(LINES, COLS, 0, 0, NULL);
  if (!stdscr || !curscr)
    CleanExit(10);
  wclear(stdscr);
  wclear(curscr);

  return OK;
}
