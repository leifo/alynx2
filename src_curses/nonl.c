/* -*-C-*-
 *
 *
 * Filename : nonl.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Stop NL to NLCR mapping.
 *
 *
 * Revision History
 * ================
 *
 * $Log: nonl.c $
 * Revision 1.2  1994/06/11  17:09:06  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:45:47  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/nonl.c 1.2 1994/06/11 17:09:06 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: nonl.c $";
#endif

#include "acurses.h"


__regargs
nonl(void)
{
  CursesFlags &= ~CFLAG_NLCR;
  return OK;
}
