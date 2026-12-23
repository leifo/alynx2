/* -*-C-*-
 *
 *
 * Filename : _exit.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : CleanExit code.
 *
 *
 * Revision History
 * ================
 *
 * $Log: _exit.c $
 * Revision 1.2  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.1  91/09/07  11:53:11  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/_exit.c 1.2 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: _exit.c $";
#endif

#include "acurses.h"

__regargs
void
CleanExit(int RetCode)
{
  CleanUp();
  exit(RetCode);
}
