/* -*-C-*-
 *
 *
 * Filename : newwin.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Creat a new window.
 *
 * Revision History
 * ================
 *
 * $Log: newwin.c $
 * Revision 1.5  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.4  1994/05/29  21:18:21  WWWutz
 * fixed a horrible bug
 *
 * Revision 1.3  1994/02/26  15:29:06  WWWutz
 * header removed
 *
 * Revision 1.2  1994/02/10  12:15:37  WWWutz
 * printf outdefined on AMMSONLY
 *
 * Revision 1.1  91/09/07  11:44:45  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/newwin.c 1.5 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: newwin.c $";
#endif

#include "acurses.h"

__regargs
WINDOW *newwin(unsigned int NLines,
               unsigned int NCols,
               unsigned int StartLine,
               unsigned int StartCol)
{
  WINDOW *WinPtr;

  if(!(WinPtr = CreatWindow(NLines, NCols, StartLine, StartCol, NULL))) {
#ifndef AMMSONLY
    printf("WARNING - newwin() failed, returning stdscr !!\n");
#endif
    return stdscr;  /* Failed */
  }
  wclear(WinPtr);
  return WinPtr;
}
