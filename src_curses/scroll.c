/* -*-C-*-
 *
 *
 * Filename : scroll.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Scrolls the screen up one line.
 *
 *
 * Revision History
 * ================
 *
 * $Log: scroll.c $
 * Revision 1.3  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.2  91/12/28  14:00:44  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/07  11:46:39  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/scroll.c 1.3 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: scroll.c $";
#endif

#include "acurses.h"


__regargs
scroll(WINDOW *WinPtr)
{
  if(!(CursesFlags & CFLAG_INITSCR))
    return ERR;
  
  Scroll(WinPtr, WinPtr->ScrollTop, WinPtr->ScrollBot, SCROLL_UP);
  return OK;
}
