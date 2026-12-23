/* -*-C-*-
 *
 *
 * Filename : keypad.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Enables tranlation of special keys.
 *
 *
 * Revision History
 * ================
 *
 * $Log: keypad.c $
 * Revision 1.2  1994/06/11  17:11:16  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:43:44  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/keypad.c 1.2 1994/06/11 17:11:16 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: keypad.c $";
#endif

#include "acurses.h"


__regargs
keypad(WINDOW *WinPtr, char flag)
{
  if(flag)
    CursesFlags |= CFLAG_KEYPAD;
  else
    CursesFlags &= ~CFLAG_KEYPAD;
  return OK;
}
