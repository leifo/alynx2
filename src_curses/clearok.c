/* -*-C-*-
 *
 *
 * Filename : clearok.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Makes it legal to clear the screen on next refresh.
 *
 *
 * Revision History
 * ================
 *
 * $Log: clearok.c $
 * Revision 1.2  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.1  91/09/07  11:40:40  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/clearok.c 1.2 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: clearok.c $";
#endif

#include "acurses.h"


__regargs
clearok(WINDOW *WinPtr, int flag)
{
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
  WinPtr->_clear = (flag) ? TRUE : FALSE;
  
  return OK;
}
