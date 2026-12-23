/* -*-C-*-
 *
 *
 * Filename : wstandout.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Enter standout mode (INVERSE)
 *
 *
 * Revision History
 * ================
 *
 * $Log: wstandout.c $
 * Revision 1.3  1994/06/12  15:08:30  WWWutz
 * rcsid removed
 *
 * Revision 1.2  1994/05/26  09:25:16  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:52:31  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wstandout.c 1.3 1994/06/12 15:08:30 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wstandout.c $";
#endif

#include "curses.h"


__regargs
wstandout(WINDOW *WinPtr)
{
  if(!WinPtr)
    return ERR;
  
  WinPtr->_attrs |= A_STANDOUT;
}
