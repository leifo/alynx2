/* -*-C-*-
 *
 *
 * Filename : waddstr.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Adds a string to the display buffer.
 *
 * Revision History
 * ================
 *
 * $Log: waddstr.c $
 * Revision 1.9  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.8  1994/02/20  14:18:34  WWWutz
 * optimized WinPtr->LnArry[WinPtr->_cury]
 *
 * Revision 1.7  1994/02/20  14:00:07  WWWutz
 * header removed
 *
 * Revision 1.6  92/06/21  01:12:54  sie
 * Indentation.
 * 
 * Revision 1.5  92/06/10  23:44:49  sie
 * Added serial support.
 * 
 * Revision 1.4  92/01/25  23:55:34  sie
 * Used define for TABSIZE rather than a hard coded 8.
 * 
 * Revision 1.3  91/12/28  22:45:23  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.2  91/12/28  14:01:00  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/28  18:09:36  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/waddstr.c 1.9 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: waddstr.c $";
#endif

#include "acurses.h"


__regargs
waddstr(WINDOW *WinPtr, char *Str)
{
  register struct lnel *cury;

  if(!*Str)
    return OK;

  cury=&WinPtr->LnArry[WinPtr->_cury];

  cury->Touched = TRUE;
  cury->StartCol = min(cury->StartCol, WinPtr->_curx);
  if(WinPtr->ParentWin) {
    WinPtr->ParentWin->LnArry[WinPtr->_cury + WinPtr->_begy].Touched = TRUE;
    WinPtr->ParentWin->LnArry[WinPtr->_cury + WinPtr->_begy].StartCol =
	 min(WinPtr->ParentWin->LnArry[WinPtr->_cury + WinPtr->_begy].StartCol,
	     WinPtr->_curx + WinPtr->_begx);
  }
  while(*Str) {
    switch(*Str) {
    case '\t':
      do {
        cury->Line[WinPtr->_curx] = ' ';
        cury->ATTRS[WinPtr->_curx++] = WinPtr->_attrs;
      } while(WinPtr->_curx % TABSIZE);
      break;
    case '\n':
      cury->EndCol = max(cury->EndCol, WinPtr->_curx - 1);
      wclrtoeol(WinPtr);
      if(WinPtr->ParentWin)
        WinPtr->ParentWin->LnArry[WinPtr->_cury+WinPtr->_begy].EndCol =
		 max(WinPtr->ParentWin->LnArry[WinPtr->_cury+WinPtr->_begy].EndCol,
			 WinPtr->_curx+WinPtr->_begx-1);
      WinPtr->_curx=0;
      WinPtr->_cury++;
      cury=&WinPtr->LnArry[WinPtr->_cury]; /* cury neu setzen */

      if(WinPtr->_cury > WinPtr->ScrollBot) {
        if(WinPtr->_scroll)
          scroll(WinPtr);
        WinPtr->_cury = WinPtr->ScrollBot;
        cury=&WinPtr->LnArry[WinPtr->_cury]; /* cury neu setzen */
      }
      if(*(Str + 1)) {  /* If there is more then touch this line too */
        cury->Touched = TRUE;
        cury->StartCol = min(cury->StartCol, WinPtr->_curx);
        if(WinPtr->ParentWin) {
          WinPtr->ParentWin->LnArry[WinPtr->_cury+WinPtr->_begy].Touched = TRUE;
          WinPtr->ParentWin->LnArry[WinPtr->_cury+WinPtr->_begy].StartCol =
		   min(WinPtr->ParentWin->LnArry[WinPtr->_cury+WinPtr->_begy].StartCol,
			   WinPtr->_curx+WinPtr->_begx);
        }
      }
    break;
    default:
      cury->Line[WinPtr->_curx] = *Str;
      cury->ATTRS[WinPtr->_curx] = WinPtr->_attrs;
      WinPtr->_curx++;
      break;
    } /* switch */
    if(WinPtr->_curx > WinPtr->_maxx) { /* If gone off end of line */
      cury->EndCol = WinPtr->_maxx;
      WinPtr->_curx = 0;
      WinPtr->_cury++;

      cury=&WinPtr->LnArry[WinPtr->_cury]; /* cury neu setzen */

      if(WinPtr->_scroll) {
        if(WinPtr->_cury > WinPtr->ScrollBot) {
          scroll(WinPtr);
          WinPtr->_cury = WinPtr->ScrollBot;
          cury=&WinPtr->LnArry[WinPtr->_cury]; /* cury neu setzen */
        }
      }
      if(WinPtr->_cury > WinPtr->_maxy) {
        WinPtr->_cury = WinPtr->_maxy;
        cury=&WinPtr->LnArry[WinPtr->_cury]; /* cury neu setzen */
      }
      if(*(Str + 1)) {  /* If there is more then touch this line too */

        cury->Touched = TRUE;
        cury->StartCol = WinPtr->_begx;
        if(WinPtr->ParentWin) {
          WinPtr->ParentWin->LnArry[WinPtr->_cury+WinPtr->_begy].Touched=TRUE;
          WinPtr->ParentWin->LnArry[WinPtr->_cury+WinPtr->_begy].StartCol=
            min(WinPtr->ParentWin->LnArry[WinPtr->_cury + WinPtr->_begy].StartCol,
			    WinPtr->_begx);
        }
      }
    } /* if gone off end of line */
  Str++;
} /* while (*Str) */
  cury->EndCol = max(cury->EndCol, WinPtr->_curx - 1);
  if(WinPtr->ParentWin)
    WinPtr->ParentWin->LnArry[WinPtr->_cury+WinPtr->_begy].EndCol =
	 max(WinPtr->ParentWin->LnArry[WinPtr->_cury+WinPtr->_begy].EndCol,
		 WinPtr->_curx+WinPtr->_begx-1);
  return OK;
}
