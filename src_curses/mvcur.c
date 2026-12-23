/* -*-C-*-
 *
 *
 * Filename : mvcur.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Move the cursor.
 *
 *
 * Revision History
 * ================
 *
 * $Log: mvcur.c $
 * Revision 1.7  1995/03/01  00:08:46  wwwutz
 * removed pos-checkings on ansioutput (seemed to fail)
 *
 * Revision 1.6  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.5  1994/02/15  20:25:13  WWWutz
 * Header removed
 * -
 *
 * Revision 1.4  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.3  1993/12/17  17:32:43  WWWutz
 * *** empty log message ***
 *
 * Revision 1.2  92/06/10  23:44:44  sie
 * Added serial support.
 * 
 * Revision 1.1  91/09/07  11:44:04  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/mvcur.c 1.7 1995/03/01 00:08:46 wwwutz Exp wwwutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: mvcur.c $";
#endif

#include "acurses.h"


__regargs
mvcur(int CurLine, int CurCol, int NewLine, int NewCol)
{
#ifndef AMMSONLY
  if(CursesType == CUST_CURSES) {
    /* Could check CurLine and CurCol but this would make it fail too often */
    ZapCursor();
    CursorLine = NewLine;
    CursorCol = NewCol;
    DrawCursor();
  } else if(CursesType == ANSI_CURSES) {
	if ((NewLine!=CurLine) || (NewCol!=CurCol))
    	ANSIMove(NewLine, NewCol);
    CursorLine = NewLine;
    CursorCol = NewCol;
  } else 
#endif
  if(CursesType == AMMS_CURSES) {
	if ((NewLine!=CurLine) || (NewCol!=CurCol))
	    AMMSMove(NewLine, NewCol);
    CursorLine = NewLine;
    CursorCol = NewCol;
  }

  return OK;
}
