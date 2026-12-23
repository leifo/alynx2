/* -*-C-*-
 *
 *
 * Filename : startcolour.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Init to start using colours.
 *
 * Revision History
 * ================
 *
 * $Log: startcolour.c $
 * Revision 1.3  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.2  91/12/30  11:52:27  sie
 * This now sets DEPTH to 3.
 * 
 * Revision 1.1  91/09/07  11:47:04  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/startcolour.c 1.3 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: startcolour.c $";
#endif

#include "curses.h"


__regargs
start_color(void)
{
  DEPTH=3;
  return OK;			/* No init required to get colours going */
}
