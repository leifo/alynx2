/* -*-C-*-
 *
 *
 * Filename : wdelch.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Deletes the char at the current location in the buffer.
 *            All chars to the right are slid left to fill the gap.
 *
 *
 * $Log: wdelch.c $
 * Revision 1.4  1994/02/28  16:52:54  WWWutz
 * optimized lnel *
 *
 * Revision 1.3  1994/02/28  16:51:02  WWWutz
 * header removed
 *
 * Revision 1.2  91/12/28  14:01:16  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/07  11:49:51  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wdelch.c 1.4 1994/02/28 16:52:54 WWWutz Exp WWWutz $";
*/
static char *rcsid = "$RCSfile: wdelch.c $";

#include "acurses.h"


__regargs
wdelch(WINDOW *WinPtr)
{
  struct lnel *lnel;
  int i;
  
  lnel=&WinPtr->LnArry[WinPtr->_cury];
  /* shuffle line along to the left */
  for (i = WinPtr->_curx; i < WinPtr->_maxx; i++)
    lnel->Line[i] = lnel->Line[i+1];
  lnel->Line[i] = ' ';  /* Blank last char */
  lnel->StartCol = min(lnel->StartCol, WinPtr->_curx);
  lnel->EndCol = WinPtr->_maxx;
  lnel->Touched = TRUE;
  
  return OK;
}
