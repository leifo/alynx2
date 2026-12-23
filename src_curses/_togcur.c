/* -*-C-*-
 *
 *
 * Filename : _togcur.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Toggle the cursor on/off.
 *
 * Revision History
 * ================
 *
 * $Log: _togcur.c,v $
 * Revision 1.5  1994/02/10  12:46:11  WWWutz
 * outdefined all for AMMSONLY
 *
 * Revision 1.4  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.3  92/06/10  23:45:17  sie
 * Added serial support.
 * 
 * Revision 1.2  92/01/25  23:57:26  sie
 * Now uses FontHeight and FontWidth.
 * 
 * Revision 1.1  91/09/07  11:53:30  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/_togcur.c,v 1.5 1994/02/10 12:46:11 WWWutz Exp WWWutz $";
*/
static char *rcsid = "$RCSfile: _togcur.c,v $";

#include "acurses.h"

#ifndef AMMSONLY
__regargs
void
ToggleCursor(int Line, int Col)
{
  if(CursesType == CUST_CURSES) {
//    SetDrMd(RPort, JAM2 | INVERSVID | COMPLEMENT);
    SetDrMd(RPort, JAM2 | COMPLEMENT);
    Move(RPort, TextOriginX + Col*FontWidth, TextOriginY + FontBase+Line*FontHeight);
    Text(RPort, " ", 1);
  }
}
#else
#pragma msg 105 ignore
#endif
