/* -*-C-*-
 *
 *
 * Filename : _scroll.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : scrolls any region of lines up or down by one line.
 *
 * Revision History
 * ================
 *
 * $Log: _scroll.c $
 * Revision 1.10  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.9  1994/04/08  18:38:35  WWWutz
 * some changes from v2.10
 *
 * Revision 1.8  1994/02/28  16:23:39  WWWutz
 * optimized lnel *
 *
 * Revision 1.7  1994/02/28  16:18:35  WWWutz
 * removed header
 *
 * Revision 1.6  92/06/21  01:14:47  sie
 * Now marks scroll lines as requiring refreshing.
 * 
 * Revision 1.5  92/06/10  23:45:15  sie
 * Added serial support.
 * 
 * Revision 1.4  91/12/30  10:31:10  sie
 * Removed LRLine and LRATTRS.
 * The speed increase caused by them was too insignificant.
 * 
 * Revision 1.3  91/12/28  22:46:25  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.2  91/12/28  14:02:06  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/07  11:53:21  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/_scroll.c 1.10 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: _scroll.c $";
#endif

#include <string.h>
#include "acurses.h"


__regargs
Scroll(WINDOW *WinPtr, int Top, int Bottom, int Direction)
{
  struct lnel *lnelD,*lnelS;
  int Step, SLine, DLine;
  char *TLine;
  UBYTE *TATTRS;
  
  /* Store pointers to line that will be lost */
  if(Direction == SCROLL_UP) {
    Step = +1;
    DLine = Top;
    SLine = Top + Step;
  } else {
    Step = -1;
    DLine = Bottom;
    SLine = Bottom + Step;
  }
  TATTRS = WinPtr->LnArry[DLine].ATTRS;
  TLine = WinPtr->LnArry[DLine].Line;
  /* Move the lines */
  for(;;) {
	lnelD=&WinPtr->LnArry[DLine];
	lnelS=&WinPtr->LnArry[SLine];
    /* This line now needs refreshing */
    lnelD->Touched = TRUE;
    lnelD->StartCol = 0;
    lnelD->EndCol = WinPtr->_maxx;
    /* check if we've finished */
    if((Direction == SCROLL_UP) && (DLine >= Bottom))
      break;  /* Done */
    if((Direction == SCROLL_DOWN) && (DLine <= Top))
      break;  /* Done */
    /* move the lines and attrs */
    lnelD->Line = lnelS->Line;
    lnelD->ATTRS = lnelS->ATTRS;
/*    memset(lnelD->ATTRS, WinPtr->_attrs, WinPtr->_maxx+1); */
    /* next line */
    SLine += Step;
    DLine += Step;
  }
  /* Blank the Temp line */
  memset(TLine, ' ', WinPtr->_maxx+1);
  memset(TATTRS, WinPtr->_attrs, WinPtr->_maxx+1);
  /* move in temp line */
  WinPtr->LnArry[DLine].Line = TLine;
  WinPtr->LnArry[DLine].ATTRS = TATTRS;
  WinPtr->_curx = 0;            /* back to left margin */
  
  return OK;
}
