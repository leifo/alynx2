/* -*-C-*-
 *
 *
 * Filename : wsetsignal
 *
 * Author   : P. Marquardt
 *
 * Date     : Thu May 26 09:26:05 1994
 *
 * Desc     : 
 *
 *
 * Revision History
 * ================
 *
 * $Log: wsetsignal.c $
 * Revision 1.2  1994/06/11  17:15:11  WWWutz
 * rcsfile removed
 *
 * Revision 1.1  1994/06/01  11:26:45  WWWutz
 * Initial revision
 *
 * Revision 1.2  1994/05/26  09:25:16  WWWutz
 * header removed
 *
 * Revision 1.1  91/09/07  11:52:31  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wsetsignal.c 1.2 1994/06/11 17:15:11 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wsetsignal.c $";
#endif

#include "curses.h"
#include <proto/exec.h>

__regargs
wsetsignal(WINDOW *WinPtr,UBYTE *signum)
{
  UBYTE sig;
  if (!WinPtr)
    return ERR;
  if (WinPtr->SigBit!=255)
    return ERR;
  if ((sig = AllocSignal(-1))==-1) {
	if (signum) *signum = 255;
	return ERR;
  }
  WinPtr->SigBit  = sig;
  if (signum) *signum = sig;
  return OK;
}

__regargs
wfreesignal(WINDOW *WinPtr,UBYTE *signum)
{
  if (!WinPtr)
    return ERR;
  if (WinPtr->SigBit==255)
    return ERR;
  FreeSignal(WinPtr->SigBit);
  if (signum!=NULL)
	  *signum = 255;
  return OK;
}
