/* -*-C-*-
 *
 *
 * Filename : _drawcur.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Draw cursor.
 *
 *
 * Revision History
 * ================
 *
 * $Log: _drawcur.c $
 * Revision 1.6  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.5  1994/02/15  20:24:54  WWWutz
 * Header removed
 *
 * Revision 1.4  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.3  1993/12/17  17:31:58  WWWutz
 * *** empty log message ***
 *
 * Revision 1.2  92/06/10  23:45:14  sie
 * Added serial support.
 * 
 * Revision 1.1  91/09/07  11:53:05  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/_drawcur.c 1.6 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: _drawcur.c $";
#endif

#include "acurses.h"


__regargs
void
DrawCursor(void)
{
  if((CursesType == ANSI_CURSES)||(CursesType == AMMS_CURSES))
    mvcur(LCursorLine, LCursorCol, CursorLine, CursorCol);
#ifndef AMMSONLY
  else {
    /* The native status line only needs a caret while accepting input. */
    if ((CursesFlags & CFLAG_CURSOR) &&
        (CursorLine != LINES - 1 || NativeStatusEditing())) {
      ToggleCursor(CursorLine, CursorCol);
      LCursorCol = CursorCol;
      LCursorLine = CursorLine;
    } else {
      LCursorCol = -1;
      LCursorLine = -1;
    }
  }
#endif

}
