/* -*-C-*-
 *
 *
 * Filename : echo.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Enables screen echo.
 *
 *
 * Revision History
 * ================
 *
 * $Log: echo.c $
 * Revision 1.2  1994/06/12  15:03:17  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:41:26  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/echo.c 1.2 1994/06/12 15:03:17 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: echo.c $";
#endif

#include "acurses.h"

__regargs
echo(void)
{
  CursesFlags |= CFLAG_ECHO;
  return OK;
}
