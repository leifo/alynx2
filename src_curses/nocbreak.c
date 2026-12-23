/* -*-C-*-
 *
 *
 * Filename : nocbreak.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Leave cbreak mode.
 *
 *
 * Revision History
 * ================
 *
 * $Log: nocbreak.c $
 * Revision 1.5  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.4  1994/02/10  12:42:55  WWWutz
 * outdefined canonmode for AMMSONLY
 *
 * Revision 1.3  1993/12/17  17:31:26  WWWutz
 * *** empty log message ***
 *
 * Revision 1.2  92/06/10  23:44:46  sie
 * Added serial support.
 * 
 * Revision 1.1  91/09/07  11:45:05  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/nocbreak.c 1.5 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: nocbreak.c $";
#endif

#include "acurses.h"


__regargs
nocbreak(void)
{
#ifndef AMMSONLY
  if(CursesType == ANSI_CURSES && ifh)
    CanonMode(ifh);
#endif
  
  CursesFlags &= ~CFLAG_CBREAK;
  return OK;
}
