/* -*-C-*-
 *
 *
 * Filename : flash.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Flashes the screen.
 *
 * Revision History
 * ================
 *
 * $Log: flash.c $
 * Revision 1.5  1994/06/12  15:04:19  WWWutz
 * header removed
 *
 * Revision 1.4  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.3  1993/12/17  18:15:50  WWWutz
 * *** empty log message ***
 *
 * Revision 1.2  92/06/10  23:44:37  sie
 * Added serial support.
 * 
 * Revision 1.1  91/09/07  11:41:54  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/flash.c 1.5 1994/06/12 15:04:19 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: flash.c $";
#endif

#include "acurses.h"


__regargs
flash(void)
{
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
#ifndef AMMSONLY
  if(CursesType == CUST_CURSES)
    DisplayBeep(CursesScreen);
  if(CursesType == ANSI_CURSES)
    ANSIFlash();
#endif
  if(CursesType == AMMS_CURSES)
    AMMSFlash();
  
  return OK;
}
