/* -*-C-*-
 *
 *
 * Filename : wattrset.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Set attributes.
 *
 *
 * Revision History
 * ================
 *
 * $Log: wattrset.c $
 * Revision 1.5  1995/04/16  16:50:28  wwwutz
 * made CursesResetColor global
 *
 * Revision 1.4  1994/06/11  17:08:03  WWWutz
 * header removed
 *
 * Revision 1.3  1994/02/13  19:29:12  WWWutz
 * changed COLOR_WHITE to 7
 *
 * Revision 1.2  91/12/28  22:45:32  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.1  91/09/07  11:49:22  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/wattrset.c 1.5 1995/04/16 16:50:28 wwwutz Exp wwwutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wattrset.c $";
#endif

#include "acurses.h"


__regargs
wattrset(WINDOW *WinPtr, UBYTE attr)
{
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
  /*
   *  Older code may inadvertently reset the attributes and set the
   *  forground colour to 0, in this case, set it to white.
   */
  if(!(attr & A_CLRPART))
    attr = (attr & A_ATRPART) | CursesResetColor[CursesType];
/*
    attr |= COLOR_WHITE;
*/
  
  WinPtr->_attrs = attr;
  return OK;
}
