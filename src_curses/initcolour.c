/* -*-C-*-
 *
 *
 * Filename : initcolour.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Sets a colour register.
 *
 *
 * Revision History
 * ================
 *
 * $Log: initcolour.c $
 * Revision 1.5  1994/02/28  15:31:00  WWWutz
 * header removed
 *
 * Revision 1.4  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.3  92/06/10  23:44:39  sie
 * Added serial support.
 * 
 * Revision 1.2  91/09/28  18:33:17  sie
 * DEPTH instead on NPLANES.
 * 
 * Revision 1.1  91/09/07  11:43:26  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/initcolour.c 1.5 1994/02/28 15:31:00 WWWutz Exp WWWutz $";
*/
static char *rcsid = "$RCSfile: initcolour.c $";

#include <exec/types.h>
#include "acurses.h"


__regargs
init_color(WORD n, UWORD r, UWORD g, UWORD b)
{
#ifndef AMMSONLY
  if(n<0 || n>=(1<<DEPTH) || r>1000 || g>1000 || b>1000)
    return ERR;
  if(CursesType == CUST_CURSES)
    SetRGB4(VPort, n, r*15/1000, g*15/1000, b*15/1000);
#endif
  return OK;
}
