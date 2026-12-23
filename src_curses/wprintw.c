/* -*-C-*-
 *
 *
 * Filename : wprintw.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Curses printf().
 *
 * Revision History
 * ================
 *
 * $Log: wprintw.c $
 * Revision 1.2  1994/06/12  15:07:00  WWWutz
 * rcsid removed
 *
 * Revision 1.1  1993/12/17  17:19:28  WWWutz
 * Initial revision
 *
 * Revision 1.1  91/09/07  11:52:03  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wprintw.c 1.2 1994/06/12 15:07:00 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wprintw.c $";
#endif

#include "acurses.h"
#include <stdarg.h>


wprintw(WINDOW *WinPtr, char *fmt, ...)
{
  int Ret;
  char buffer[BUFSIZ];
  va_list ap;
  
  va_start(ap, fmt);
  Ret = vsprintf(buffer, fmt, ap);
  waddstr(WinPtr, buffer);
  return Ret;
}
