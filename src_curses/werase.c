/* -*-C-*-
 *
 *
 * Filename : werase.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Empties the screen buffer.
 *
 *
 * Revision History
 * ================
 *
 * $Log: werase.c $
 * Revision 1.5  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.4  1994/02/28  16:10:46  WWWutz
 * header removed
 *
 * Revision 1.3  91/12/30  10:31:21  sie
 * Removed LRLine and LRATTRS.
 * The speed increase caused by them was too insignificant.
 * 
 * Revision 1.2  91/12/28  14:01:21  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/07  11:50:02  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/werase.c 1.5 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: werase.c $";
#endif

#include "acurses.h"


__regargs
werase(WINDOW *WinPtr)
{
  struct lnel *lnel;
  int Line;
  
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
  /* Blank screen image */
  for(Line=0; Line<WinPtr->NLines; Line++) {
	lnel=&WinPtr->LnArry[Line];
    memset(lnel->Line, ' ', WinPtr->_maxx + 1);
    memset(lnel->ATTRS, WinPtr->_attrs, WinPtr->_maxx+1);
    lnel->Touched = TRUE;
    lnel->StartCol = 0;
    lnel->EndCol = WinPtr->_maxx;
  }
  WinPtr->_curx = 0;
  WinPtr->_cury = 0;
  return OK;
}
