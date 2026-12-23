/* -*-C-*-
 *
 *
 * Filename : printw.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : printf()
 *
 *
 * Disclaimer
 * ==========
 *
 * No implication is made as to this code being fit for any purpose at all.
 * I (the author) shall not be held responsible for any loss of data or damage 
 * to property that may result from its use or misuse.
 *
 *
 * Revision History
 * ================
 *
 * $Log: printw.c $
 * Revision 1.2  1994/06/11  17:06:57  WWWutz
 * header removed
 *
 * Revision 1.1  1993/12/17  17:19:23  WWWutz
 * Initial revision
 *
 * Revision 1.1  91/09/07  11:45:59  sie
 * Initial revision
 * 
 *
 */

#ifndef AMMSONLY
static char *rcsid = "$RCSfile: printw.c $";
#endif

#include "curses.h"
#include <stdarg.h>


printw(char *fmt, ...)
{
  int Ret;
  char buffer[BUFSIZ];
  va_list ap;
  
  va_start(ap, fmt);
  Ret = vsprintf(buffer, fmt, ap);
  waddstr(stdscr, buffer);
  return Ret;
}
