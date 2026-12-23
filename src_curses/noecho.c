/* -*-C-*-
 *
 *
 * Filename : noecho.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Disables screen echo.
 *
 *
 * Revision History
 * ================
 *
 * $Log: noecho.c $
 * Revision 1.2  1994/06/11  17:16:46  WWWutz
 * rcsfile removed
 * .,
 *
 * Revision 1.1  91/09/07  11:45:42  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/noecho.c 1.2 1994/06/11 17:16:46 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: noecho.c $";
#endif

#include "acurses.h"


__regargs
noecho(void)
{
  CursesFlags &= ~CFLAG_ECHO;
  return OK;
}
