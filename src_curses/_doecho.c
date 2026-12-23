/* -*-C-*-
 *
 *
 * Filename : _doecho.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Echos one character.
 *
 * Revision History
 * ================
 *
 * $Log: _doecho.c $
 * Revision 1.14  1995/07/04  13:38:38  wwwutz
 * added missing print of buffer in ansi-mode
 * fixed fontcalculation
 *
 * Revision 1.13  1995/04/16  16:50:28  wwwutz
 * made CursesResetColor global
 *
 * Revision 1.12  1995/04/10  15:05:56  wwwutz
 * fixed pointerstuff
 * added CursesANSIColors for color-mapping
 *
 * Revision 1.11  1994/06/18  22:44:36  WWWutz
 * fixed AnsiSeqs
 *
 * Revision 1.10  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.9  1994/02/14  01:36:29  WWWutz
 * changed vfarbe to reset for colour 7
 *
 * Revision 1.8  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.7  1994/01/24  19:49:51  WWWutz
 * AMMS-Codes added
 *
 * Revision 1.6  1994/01/14  01:19:02  WWWutz
 * small fixes
 *
 * Revision 1.5  1993/12/17  17:34:34  WWWutz
 * *** empty log message ***
 *
 * Revision 1.4  92/06/10  23:45:10  sie
 * Added serial support.
 * 
 * Revision 1.3  91/12/30  10:31:24  sie
 * Removed LRLine and LRATTRS.
 * The speed increase caused by them was too insignificant.
 * 
 * Revision 1.2  91/12/28  14:02:00  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.1  91/09/07  11:52:57  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/_doecho.c 1.14 1995/07/04 13:38:38 wwwutz Exp wwwutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: _doecho.c $";
#endif

#include <fcntl.h>
#include "acurses.h"

__regargs
void DoEcho(WINDOW *WinPtr, char c)
{
  char Buffer[ANSIBUFSIZ];
  
  if(c == BS || c == CR)        /* Don't echo Backspace or Return */
    return;

#ifndef AMMSONLY
  if(CursesType == CUST_CURSES) {
    short x, y;

    x = CursorCol * FontWidth;
    y = FontBase + CursorLine * FontHeight;
    ZapCursor();
    SetDrMd(RPort, JAM2);
    SetAPen(RPort, WinPtr->_attrs & A_CLRPART);
    Move(RPort, x, y);
    Text(RPort, &c, 1);
    DrawCursor();
  } else if(CursesType == ANSI_CURSES) {
    ANSIMove(CursorLine, CursorCol);
    if(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_ATRPART) {
      sprintf(Buffer, "\033[0;%d;40m", CursesANSIColors[(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_CLRPART)]+30);
      if(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_BOLD)
	Buffer[2] = '1';
      if(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_UNDERLINE)
	Buffer[2] = '4';
      if(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_STANDOUT)
	Buffer[2] = '7';
      write(1, Buffer, strlen(Buffer)); // WWW_FIX Tue Jul  4 13:33:07 1995 was missing
    }
    write(1, &c, 1);
    if(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_ATRPART)
      write(1, "\033[0m", 4);
  } else
#endif
  if(CursesType == AMMS_CURSES) {
    AMMSMove(CursorLine, CursorCol);
    if (WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_ATRPART) {
      if ((WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_CLRPART)==CursesResetColor[CursesType])
		strcpy(Buffer, ANSISEQ_RESET);
	  else
/* HIT */		sprintf(Buffer, ANSISEQ_FGCOL, WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_CLRPART);
      if(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_BOLD)
		strcat(Buffer,ANSISEQ_BOLD);
      if(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_UNDERLINE)
		strcat(Buffer,ANSISEQ_ULINE);
      if(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_STANDOUT) {
		strcat(Buffer,ANSISEQ_REVERS);
	  }
      MBPrint(Buffer);
    } else
    if (WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_CLRPART) {
      if ((WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_CLRPART)==CursesResetColor[CursesType])
		strcpy(Buffer, ANSISEQ_RESET);
	  else
		sprintf(Buffer, ANSISEQ_FGCOL, WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_CLRPART);
      MBPrint(Buffer);
	}
    MBPutChar(c);
    if(WinPtr->LnArry[CursorLine].ATTRS[CursorCol] & A_ATRPART)
      MBPrint(ANSISEQ_RESET);
  }

  /* Update curscr */
  if(WinPtr != curscr) {
    wmove(curscr, CursorLine, CursorCol);
    waddch(curscr, c);
  }
  /* Update Line structure */
  WinPtr->LnArry[CursorLine-WinPtr->_begy].Line[CursorCol-WinPtr->_begx] = c;
  WinPtr->LnArry[CursorLine-WinPtr->_begy].ATTRS[CursorCol-WinPtr->_begx] = WinPtr->_attrs;
  /* Move current position one to the right */
#if 1
  if((WinPtr->_curx)+1 > WinPtr->_maxx)
    WinPtr->_curx = WinPtr->_maxx;
  else
	++WinPtr->_curx;
#else
  if(++WinPtr->_curx > WinPtr->_maxx)
    WinPtr->_curx = WinPtr->_maxx;
#endif
  mvcur(CursorLine, CursorCol, CursorLine, CursorCol + 1);
}
