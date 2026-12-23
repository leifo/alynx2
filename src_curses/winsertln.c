/* -*-C-*-
 *
 *
 * Filename : winsertln.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Insert a line, scroll all lines below down one.
 * Revision History
 * ================
 *
 * $Log: winsertln.c,v $
 * Revision 1.2  1995/04/17  13:14:00  wwwutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:51:41  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/winsertln.c,v 1.2 1995/04/17 13:14:00 wwwutz Exp wwwutz $";
*/
static char *rcsid = "$RCSfile: winsertln.c,v $";

#include "acurses.h"


__regargs
winsertln(WINDOW *WinPtr)
{
  Scroll(WinPtr, WinPtr->_cury, WinPtr->_maxy, SCROLL_DOWN);
  return OK;
}
