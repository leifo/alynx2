/* -*-C-*-
 *
 *
 * Filename : waddch.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Adds a single char to the display buffer.
 *
 *
 * Revision History
 * ================
 *
 * $Log: waddch.c $
 * Revision 1.2  1994/06/11  17:18:17  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:48:54  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/waddch.c 1.2 1994/06/11 17:18:17 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: waddch.c $";
#endif

#include "curses.h"


__regargs
waddch(WINDOW *WinPtr, char c)
{
  char *str = " ";
  
  *str = c;
  return waddstr(WinPtr, str);
}
