/* -*-C-*-
 *
 *
 * Filename : winch.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Reads char at current screen position.
 *
 * Revision History
 * ================
 *
 * $Log: winch.c $
 * Revision 1.3  1994/06/18  22:44:36  WWWutz
 * fixed AnsiSeqs
 *
 * Revision 1.2  91/12/28  14:01:29  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/07  11:50:24  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/winch.c 1.3 1994/06/18 22:44:36 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: winch.c $";
#endif

#include "acurses.h"


__regargs
winch(WINDOW *WinPtr)
{
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
  return (int)WinPtr->LnArry[WinPtr->_cury].Line[WinPtr->_curx];
}
