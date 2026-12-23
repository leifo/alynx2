/* -*-C-*-
 *
 *
 * Filename : _zapcur.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Remove cursor from screen.
 *
 * Revision History
 * ================
 *
 * $Log: _zapcur.c $
 * Revision 1.4  1994/06/11  17:15:46  WWWutz
 * rcsfile removed
 *
 * Revision 1.3  1994/04/08  18:46:26  WWWutz
 * removed header
 *
 * Revision 1.2  1994/02/10  12:47:56  WWWutz
 * outdefined ToggleCursor for AMMSONLY
 *
 * Revision 1.1  91/09/07  11:53:36  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/_zapcur.c 1.4 1994/06/11 17:15:46 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: _zapcur.c $";
#endif

#include "acurses.h"

__regargs
void
ZapCursor(void)
{
#ifndef AMMSONLY
  /* If there was a cursor then blank it */
  if(LCursorCol >= 0 && LCursorLine >= 0)
    ToggleCursor(LCursorLine, LCursorCol);
#endif
  
  LCursorCol = LCursorLine = -1;
}
