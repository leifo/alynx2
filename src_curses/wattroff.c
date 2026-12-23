/* -*-C-*-
 *
 *
 * Filename : wattroff.c
 *
 * Author   : Peter Marquardt      (Warthog@COMMU)
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Turn off an attribute.
 *
 * Revision History
 * ================
 *
 * $Log: wattroff.c $
 * Revision 1.6  1995/04/16  16:50:28  wwwutz
 * made CursesResetColor global
 *
 * Revision 1.5  1995/04/16  15:18:19  wwwutz
 * found big nasty bug on color-handling
 *
 * Revision 1.4  1994/06/12  15:05:00  WWWutz
 * header removed
 *
 * Revision 1.3  1994/02/14  02:18:41  WWWutz
 * added setting of default color 7
 *
 * Revision 1.2  91/12/28  22:45:27  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.1  91/09/07  11:49:07  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/wattroff.c 1.6 1995/04/16 16:50:28 wwwutz Exp wwwutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wattroff.c $";
#endif

#include "acurses.h"


__regargs
wattroff(WINDOW *WinPtr, UBYTE attr)
{
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;


  /* wenn die farbe gesetzt ist, farbe resetten auf CursesResetColor[CursesType] */

  if ((WinPtr->_attrs & A_CLRPART) == (attr & A_CLRPART))
	WinPtr->_attrs = (WinPtr->_attrs & A_ATRPART) | CursesResetColor[CursesType];
//	WinPtr->_attrs |= 7;

  /* andere attribut-bits loeschen */

  WinPtr->_attrs = (WinPtr->_attrs & A_ATRPART) & ~(attr & A_ATRPART) | (WinPtr->_attrs & A_CLRPART);

//  WinPtr->_attrs &= ~attr;

//  if (!(WinPtr->_attrs & A_CLRPART))
//    WinPtr->_attrs |= 7;

  return OK;
}
