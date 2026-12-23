/* -*-C-*-
 *
 *
 * Filename : leaveok.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Removes the cursor.
 *
 *
 * Revision History
 * ================
 *
 * $Log: leaveok.c $
 * Revision 1.2  1994/06/13  19:27:17  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:43:56  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/leaveok.c 1.2 1994/06/13 19:27:17 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: leaveok.c $";
#endif

#include "acurses.h"


__regargs
leaveok(WINDOW *WinPtr, int flag)
{
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
  if(flag) {
    CursorCol = CursorLine = -1;
    CursesFlags &= ~CFLAG_CURSOR;
  } else {
    CursesFlags |= CFLAG_CURSOR;
  }
  return OK;
}
