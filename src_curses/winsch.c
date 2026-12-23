/* -*-C-*-
 *
 *
 * Filename : winsch.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Inserts a character into the screen buffer.
 *            All char to the right are slid along to make room.
 *
 * Revision History
 * ================
 *
 * $Log: winsch.c $
 * Revision 1.4  1994/02/28  16:44:06  WWWutz
 * optimized lnel *
 *
 * Revision 1.3  1994/02/28  16:41:46  WWWutz
 * header removed
 *
 * Revision 1.2  91/12/28  14:01:31  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/07  11:50:31  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/winsch.c 1.4 1994/02/28 16:44:06 WWWutz Exp WWWutz $";
*/
static char *rcsid = "$RCSfile: winsch.c $";

#include "acurses.h"


__regargs
winsch(WINDOW *WinPtr, char c)
{
  struct lnel *lnel;
  int i;
  
  /* shuffle line along to the right */
  lnel=&WinPtr->LnArry[WinPtr->_cury];
  for (i = WinPtr->_maxx; i > WinPtr->_curx; i--)
    lnel->Line[i] = lnel->Line[i-1];
  lnel->Line[i] = c;
  lnel->StartCol = min(lnel->StartCol, WinPtr->_curx);
  lnel->EndCol = WinPtr->_maxx;
  lnel->Touched = TRUE;
  
  return OK;
}
