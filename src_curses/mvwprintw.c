/* -*-C-*-
 *
 *
 * Filename : mvwprintw.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Move and print in a particullar window.
 *
 *
 * Revision History
 * ================
 *
 * $Log: mvwprintw.c $
 * Revision 1.3  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.2  1993/12/17  18:30:52  WWWutz
 * *** empty log message ***
 *
 * Revision 1.1  91/09/07  11:44:33  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/mvwprintw.c 1.3 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: mvwprintw.c $";
#endif

#include "acurses.h"
#include <stdarg.h>


mvwprintw(WINDOW *WinPtr, short int Line, short int Col, char *fmt, ...)
{
  int Ret;
  char buffer[BUFSIZ];
  va_list ap;
  
  va_start(ap, fmt);
  Ret = vsprintf(buffer, fmt, ap);
  wmove(WinPtr, Line, Col);
  waddstr(WinPtr, buffer);
  return Ret;
}
