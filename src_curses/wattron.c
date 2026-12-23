/* -*-C-*-
 *
 *
 * Filename : wattron.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Turn an attribute on.
 *
 *
 * Revision History
 * ================
 *
 * $Log: wattron.c $
 * Revision 1.4  1994/06/11  17:17:27  WWWutz
 * header removed
 *
 * Revision 1.3  92/06/10  23:44:56  sie
 * Added serial support.
 * 
 * Revision 1.2  91/12/28  22:45:29  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.1  91/09/07  11:49:15  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wattron.c 1.4 1994/06/11 17:17:27 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wattron.c $";
#endif

#include "acurses.h"



__regargs
wattron(WINDOW *WinPtr, UBYTE attr)
{
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
  /* If attributes contain a colour change then mask off old colour */
  if(attr & A_CLRPART)
    WinPtr->_attrs &= ~A_CLRPART;
  
  WinPtr->_attrs |= attr;
  return OK;
}
