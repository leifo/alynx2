/* -*-C-*-
 *
 *
 * Filename : wclear.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Clears the display.
 *
 * Revision History
 * ================
 *
 * $Log: wclear.c $
 * Revision 1.7  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.6  1994/02/28  16:08:18  WWWutz
 * optimized lnel *
 *
 * Revision 1.5  1994/02/28  16:06:15  WWWutz
 * header removed
 *
 * Revision 1.4  91/12/30  10:31:18  sie
 * Removed LRLine and LRATTRS.
 * The speed increase caused by them was too insignificant.
 * 
 * Revision 1.3  91/12/28  22:45:35  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.2  91/12/28  14:01:10  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/07  11:49:29  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wclear.c 1.7 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wclear.c $";
#endif

#include "acurses.h"


__regargs
wclear(WINDOW *WinPtr)
{
  int Line;
  struct lnel *lnel;
  
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
  for(Line=0; Line<WinPtr->NLines; Line++) {
	lnel=&WinPtr->LnArry[Line];
    memset(lnel->Line, ' ', WinPtr->_maxx + 1);
    memset(lnel->ATTRS, WinPtr->_attrs, WinPtr->_maxx+1);
    lnel->Touched = FALSE;
    lnel->StartCol = WinPtr->_maxx;
    lnel->EndCol = 0;
  }
  WinPtr->_curx = 0;
  WinPtr->_cury = 0;
  WinPtr->_clear = TRUE;
  return OK;
}
