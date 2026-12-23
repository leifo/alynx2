/* -*-C-*-
 *
 *
 * Filename : _cleanup.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Saturday 24th August 1991.
 *
 * Desc     : Free resources.
 *
 *
 * Revision History
 * ================
 *
 * $Log: _cleanup.c $
 * Revision 1.3  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.2  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.1  91/09/07  11:52:37  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/_cleanup.c 1.3 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: _cleanup.c $";
#endif

#include <fcntl.h>
#include "acurses.h"

__regargs
void
CleanUp(void)
{
#ifndef AMMSONLY
  NativeClose();
  if(GfxBase) {
    CloseLibrary((struct Library *)GfxBase);
    GfxBase = NULL;
  }
  if(IntuitionBase) {
    CloseLibrary((struct Library *)IntuitionBase);
    IntuitionBase = NULL;
  }
  if(CursesType == ANSI_CURSES)
	write(1,"\033[>1h",5);
#endif
}
