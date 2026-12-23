/* -*-C-*-
 *
 *
 * Filename : endwin.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Finished with curses, close everything and return.
 *
 * Revision History
 * ================
 *
 * $Log: endwin.c $
 * Revision 1.8  1994/06/18  22:44:36  WWWutz
 * fixed AnsiSeqs
 *
 * Revision 1.7  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.6  1994/02/14  01:39:57  WWWutz
 * added RESET on endwin
 *
 * Revision 1.5  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.4  1993/12/17  17:32:21  WWWutz
 * *** empty log message ***
 *
 * Revision 1.3  92/06/10  23:44:36  sie
 * Added serial support.
 * 
 * Revision 1.2  91/12/26  14:40:27  sie
 * removed use of Next and Prev in WinStat as linked list is no longer
 * relevant.
 * 
 * Revision 1.1  91/09/07  11:41:32  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/endwin.c 1.8 1994/06/18 22:44:36 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: endwin.c $";
#endif

#include "acurses.h"


/*
 *  Close the screen and libraries.
 */

__regargs
endwin(void)                  /* called from main prior to exit. */
{
  if(!(CursesFlags & CFLAG_INITSCR)) {  /* haven't called initscr() */
    return ERR;
  }
#ifndef AMMSONLY
  CleanUp();
#endif
  CursesFlags &= ~CFLAG_INITSCR;  /* Mark that we have called endwin() */

#ifndef AMMSONLY
  if(CursesType == ANSI_CURSES)
    ANSIMove(LINES-1, 0);
#endif
  if(CursesType == AMMS_CURSES) {
    AMMSMove(LINES-1, 0);
	MBPrint(ANSISEQ_RESET);
  }
  if(CursesFlags & CFLAG_CBREAK) {
    nocbreak();
  }
  return OK;
}
