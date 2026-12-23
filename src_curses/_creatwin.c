/* -*-C-*-
 *
 *
 * Filename : _creatwin.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Creats a new window, which may or may not be a sub window.
 *
 * Revision History
 * ================
 *
 * $Log: _creatwin.c $
 * Revision 1.13  1995/04/16  16:50:28  wwwutz
 * made CursesResetColor global
 *
 * Revision 1.12  1994/06/11  17:40:51  WWWutz
 * rcsfile removed
 *
 * Revision 1.11  1994/02/28  15:25:10  WWWutz
 * optimized with pointers
 * reformated source
 * normalizing of windowsizes
 *
 * Revision 1.10  1994/02/26  15:30:14  WWWutz
 * header removed
 *
 * Revision 1.9  1994/02/13  19:31:08  WWWutz
 * changed COLOR_WHITE to 7
 *
 * Revision 1.8  1994/02/12  22:35:55  WWWutz
 * fprintf's remove for ammsonly
 *
 * Revision 1.7  1993/12/17  17:44:29  WWWutz
 * moved errormessage to 1 string
 *
 * Revision 1.6  92/06/10  23:45:07  sie
 * Added serial support.
 * 
 * Revision 1.5  91/12/30  10:30:22  sie
 * Removed LRLine and LRATTRS.
 * The speed increase caused by them was too insignificant.
 * 
 * Revision 1.4  91/12/28  22:46:13  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.3  91/12/28  14:01:54  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.2  91/12/26  14:40:31  sie
 * removed use of Next and Prev in WinStat as linked list is no longer
 * relevant.
 * 
 * Revision 1.1  91/09/07  11:52:46  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/_creatwin.c 1.13 1995/04/16 16:50:28 wwwutz Exp wwwutz $";
*/
#ifndef AMMSONLY
static const char rcsid[] = "$RCSfile: _creatwin.c $$Revision: 1.13 $";
#endif

#include <stdlib.h>
#include "acurses.h"


/* Orig is NULL and StartCol/Line are not used for newwin() calls */
__regargs
WINDOW *CreatWindow(int NLines, int NCols, int StartLine, int StartCol, WINDOW *Orig)
{
  register struct lnel *lnel;
  int Line;
  WINDOW *NewWinPtr;
#ifndef AMMSONLY
  static const char NOMEM[] = "CreatWindow() - Not enough memory\n";
#endif

  /* If either are zero then make them max */
  if(!NLines)
    NLines = LINES - StartLine;
  if(!NCols)
    NCols = COLS - StartCol;

  if(StartLine < 0)
    StartLine = 0;
  if(StartCol < 0)
    StartCol = 0;

  if(NLines+StartLine>LINES)
	StartLine=0;
  if(NCols+StartCol>COLS)
	StartCol=0;
  
  if(NLines>LINES || NCols>COLS || StartLine>LINES || StartCol>COLS)
    return NULL;
  
  /* Create a new WINDOW structure */
  if(!(NewWinPtr=(WINDOW *)malloc(sizeof(WINDOW)))) {
#ifndef AMMSONLY
    fprintf(stderr, NOMEM);
#endif
    return NULL;
  }
  NewWinPtr->ParentWin = Orig;
  NewWinPtr->ScrollTop = 0;
  NewWinPtr->ScrollBot = NLines - 1;
  NewWinPtr->NLines = NLines;
  /* Allocate space for LnArry[] */
  if(!(NewWinPtr->LnArry = (struct lnel *)malloc(sizeof(struct lnel)*NLines))) {
#ifndef AMMSONLY
    fprintf(stderr, NOMEM);
#endif
    free(NewWinPtr);
    return NULL;
  }
  /* Allocate space for Line and ATTRS */
  for(Line = 0; Line < NLines; Line++) {
	lnel=&NewWinPtr->LnArry[Line];
    if(Orig) {  /* If this is a subwindow */
      /* Set up pointers into parent window */
      lnel->Line  = &Orig->LnArry[Line+StartLine].Line[StartCol];
      lnel->ATTRS = &Orig->LnArry[Line+StartLine].ATTRS[StartCol];
    }
	else {  /* New window, allocate space for lines */
      /* malloc lines and ATTRS */
      lnel->Line = malloc(NCols);
      lnel->ATTRS = (UBYTE *)malloc(NCols);
      if (!lnel->Line || !lnel->ATTRS) {
#ifndef AMMSONLY
        fprintf(stderr, NOMEM);
#endif
        do {
          free(lnel->Line);
          free(lnel->ATTRS);
          if (lnel == NewWinPtr->LnArry)
            break;
          --lnel;
        } while (1);
        free(NewWinPtr->LnArry);
        free(NewWinPtr);
        return NULL;
      }
    }
    lnel->Touched  = FALSE;
    lnel->StartCol = NCols;
    lnel->EndCol   = 0;
  }
  /* Initialise rest of the window structure */
  NewWinPtr->_cury  = 0;
  NewWinPtr->_curx  = 0;
  NewWinPtr->_maxy  = NLines - 1;
  NewWinPtr->_maxx  = NCols - 1;
  NewWinPtr->_begy  = StartLine;
  NewWinPtr->_begx  = StartCol;
  NewWinPtr->_flags = 0;
  NewWinPtr->_attrs   = A_NORMAL | CursesResetColor[CursesType];
  NewWinPtr->_attrs_save = NewWinPtr->_attrs;
  NewWinPtr->_clear   = FALSE;
  NewWinPtr->_scroll  = FALSE;
  NewWinPtr->_nodelay = 0;
  NewWinPtr->SigBit   = 255;
  
  return NewWinPtr;
}
