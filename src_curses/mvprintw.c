/* -*-C-*-
 *
 *
 * Filename : mvprintw.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Move then print.
 *
 *
 * Revision History
 * ================
 *
 * $Log: mvprintw.c $
 * Revision 1.2  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.1  91/09/07  11:44:10  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/mvprintw.c 1.2 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: mvprintw.c $";
#endif

#include "curses.h"
#include <stdarg.h>


mvprintw(short int Line, short int Col, char *fmt, ...)
{
  int Ret;
  char buffer[BUFSIZ];
  va_list ap;

  va_start(ap, fmt);
  Ret = vsprintf(buffer, fmt, ap);
  wmove(stdscr, Line, Col);
  waddstr(stdscr, buffer);
  return Ret;
}
