/* -*-C-*-
 *
 * $Header: WutzisSuperPladde:SAS/src/curses/src/RCS/cbreak.c 1.6 1994/06/11 17:40:51 WWWutz Exp WWWutz $
 *
 * Filename : cbreak.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Enter cbreak mode.
 *
 * Revision History
 * ================
 *
 * $Log: cbreak.c $
 * Revision 1.6  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.5  1994/02/10  12:28:55  WWWutz
 * outdefined RawMode-Stuff for AMMSONLY
 *
 * Revision 1.4  1993/12/17  15:56:21  WWWutz
 * small fix
 *
 * Revision 1.3  1993/12/17  15:53:54  WWWutz
 * removed rcsid
 *
 * Revision 1.2  92/06/10  23:44:30  sie
 * Added serial support.
 * 
 * Revision 1.1  91/09/07  11:40:16  sie
 * Initial revision
 * 
 */

#ifndef AMMSONLY
static char *rcsid = "$RCSfile: cbreak.c $";
#endif

#include "acurses.h"


__regargs
cbreak(void)
{
#ifndef AMMSONLY
  if(CursesType == ANSI_CURSES && ifh)
    RawMode(ifh);
#endif
  
  CursesFlags |= CFLAG_CBREAK;
  return OK;
}
