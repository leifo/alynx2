/* -*-C-*-
 *
 *
 * Filename : touchwin.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Makes whole window in need of a refresh.
 *
 *
 * Revision History
 * ================
 *
 * $Log: touchwin.c $
 * Revision 1.6  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.5  1994/02/28  16:32:29  WWWutz
 * optimized lnel
 *
 * Revision 1.4  1994/02/28  16:29:28  WWWutz
 * header removed
 *
 * Revision 1.3  91/12/30  10:31:07  sie
 * Removed LRLine and LRATTRS.
 * The speed increase caused by them was too insignificant.
 * 
 * Revision 1.2  91/12/28  14:00:55  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/07  11:48:40  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/touchwin.c 1.6 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: touchwin.c $";
#endif

#include "acurses.h"

__regargs
touchwin(WINDOW *WinPtr)
{
  struct lnel *lnel;
  int Line;
  
  if(!(CursesFlags & CFLAG_INITSCR))
    return ERR;
  
  for(Line=0; Line<WinPtr->NLines; Line++) {
	lnel=&WinPtr->LnArry[Line];
    lnel->Touched = TRUE;
    /* Mark whole line as refreshable */
    lnel->StartCol = 0;
    lnel->EndCol = WinPtr->_maxx;
  }
  return OK;
}
