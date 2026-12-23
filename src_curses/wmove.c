/* -*-C-*-
 *
 *
 * Filename : wmove.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Moves the cursor.
 *
 * Revision History
 * ================
 *
 * $Log: wmove.c $
 * Revision 1.3  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.2  1994/02/17  14:57:59  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:51:45  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wmove.c 1.3 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wmove.c $";
#endif

#include "acurses.h"


__regargs
wmove(WINDOW *WinPtr, short int Line, short int Col)
{
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
  if(Line<0 || Line>WinPtr->_maxy)
    return ERR;
  if(Col<0 || Col>WinPtr->_maxx)
    return ERR;
  WinPtr -> _cury = Line;
  WinPtr -> _curx = Col;
  WinPtr -> _flags |= CWF_MOVED;
  return OK;
}
