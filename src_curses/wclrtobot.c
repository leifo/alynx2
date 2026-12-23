/* -*-C-*-
 *
 *
 * Filename : wclrtobot.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Clear to bottom of screen.
 *
 * Revision History
 * ================
 *
 * $Log: wclrtobot.c $
 * Revision 1.5  1994/06/12  15:05:54  WWWutz
 * rcsid removed
 *
 * Revision 1.4  1994/02/28  16:38:42  WWWutz
 * optimized lnel *
 *
 * Revision 1.3  1994/02/28  16:34:27  WWWutz
 * header removed
 *
 * Revision 1.2  92/06/23  22:14:38  sie
 * Changed to alter the window structure directly rather than
 * using calls to other curses functions.
 * 
 * Revision 1.1  91/09/07  11:49:38  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wclrtobot.c 1.5 1994/06/12 15:05:54 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wclrtobot.c $";
#endif

#include "acurses.h"


__regargs wclrtobot(WINDOW *WinPtr)
{
  struct lnel *lnel,*lnyl;
  int line;
  
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  /* do the first line */

  lnyl=&WinPtr->LnArry[WinPtr->_cury];
  memset(&(lnyl->Line[WinPtr->_curx]),
	 ' ', WinPtr->_maxx-WinPtr->_curx+1);
  memset(&(lnyl->ATTRS[WinPtr->_curx]),
	 WinPtr->_attrs, WinPtr->_maxx-WinPtr->_curx+1);

  lnyl->StartCol = min(WinPtr->_curx, lnyl->StartCol);
  lnyl->EndCol = WinPtr->_maxx;
  lnyl->Touched = TRUE;

  /* do the rest of the lines */
  for(line=WinPtr->_cury+1; line<=WinPtr->_maxy; line++) {
	lnel=&WinPtr->LnArry[line];
    memset(lnel->Line, ' ', WinPtr->_maxx+1);
    memset(lnel->ATTRS, WinPtr->_attrs, WinPtr->_maxx+1);
    lnel->StartCol = 0;
    lnel->EndCol = WinPtr->_maxx;
    lnel->Touched = TRUE;
  }    
  return OK;
}
