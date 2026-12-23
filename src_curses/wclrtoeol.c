/* -*-C-*-
 *
 *
 * Filename : wclrtoeol.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Clear to end of line.
 *
 *
 * $Log: wclrtoeol.c $
 * Revision 1.7  1995/07/05  15:55:03  wwwutz
 * changed clearing to reset to A_NORMAL/Resetcolor
 *
 * Revision 1.6  1994/06/11  17:10:06  WWWutz
 * rcsfile removed
 *
 * Revision 1.5  1994/02/28  16:47:38  WWWutz
 * optimized lnel
 *
 * Revision 1.4  1994/02/28  16:45:37  WWWutz
 * header removed
 *
 * Revision 1.3  92/06/23  22:14:06  sie
 * Changed from a for loop to memset(), should be quicker.
 * 
 * Revision 1.2  92/06/21  01:13:20  sie
 * Now writes directly to the screen structure rather than
 * using waddstr and wmove.
 * 
 * Revision 1.1  91/09/07  11:49:45  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/wclrtoeol.c 1.7 1995/07/05 15:55:03 wwwutz Exp wwwutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wclrtoeol.c $";
#endif

#include "acurses.h"


__regargs
wclrtoeol(WINDOW *WinPtr)
{
  struct lnel *lnel;

  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;

  lnel=&WinPtr->LnArry[WinPtr->_cury];
  memset(&(lnel->Line[WinPtr->_curx]),' ', WinPtr->_maxx-WinPtr->_curx+1);
//  memset(&(lnel->ATTRS[WinPtr->_curx]),WinPtr->_attrs, WinPtr->_maxx-WinPtr->_curx+1);// WWW_FIX Tue Jul  4 15:01:44 1995
  memset(&(lnel->ATTRS[WinPtr->_curx]),A_NORMAL|CursesResetColor[CursesType], WinPtr->_maxx-WinPtr->_curx+1);// WWW_FIX Tue Jul  4 15:01:44 1995

  lnel->StartCol = min(WinPtr->_curx, lnel->StartCol);
  lnel->EndCol = WinPtr->_maxx;
  lnel->Touched = TRUE;
  return OK;
}
