/* -*-C-*-
 *
 *
 * Filename : subwin.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Make a new sub window.
 *
 * Revision History
 * ================
 *
 * $Log: subwin.c $
 * Revision 1.3  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.2  1994/05/29  21:43:49  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:47:43  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/subwin.c 1.3 1994/06/11 17:40:51 WWWutz Exp WWWutz $";
*/
static char *rcsid = "$RCSfile: subwin.c $";

#include "acurses.h"


__regargs
WINDOW *subwin(WINDOW *Orig,
               unsigned int NLines,
               unsigned int NCols,
               unsigned int StartLine,
               unsigned int StartCol)
{
  WINDOW *WinPtr;
  
  if(!(WinPtr = CreatWindow(NLines, NCols, StartLine, StartCol, Orig))) {
#ifndef AMMSONLY
    printf("WARNING - subwin() failed, returning stdscr !!\n");
#endif
    return stdscr;  /* Failed */
  }
  return WinPtr;
}
