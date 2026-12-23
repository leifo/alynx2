/* -*-C-*-
 *
 *
 * Filename : wstandend.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Leave standout mode, returnign to normal video.
 *
 *
 * Revision History
 * ================
 *
 * $Log: wstandend.c $
 * Revision 1.2  1994/06/12  15:07:48  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:52:24  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wstandend.c 1.2 1994/06/12 15:07:48 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wstandend.c $";
#endif

#include "acurses.h"


__regargs
wstandend(WINDOW *WinPtr)
{
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
  WinPtr->_attrs &= ~A_STANDOUT;
}
