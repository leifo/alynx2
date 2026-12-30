#define DEBUGCONSOLE0
/* -*-C-*-
 *
 *
 * Filename : wrefresh.c
 *
 * Author	: Simon J Raybould.	   (sie@fulcrum.bt.co.uk).
 *
 * Date		: Friday 23rd August 1991.
 *
 * Desc		: Refresh a window, sending output to the screen.
 *
 * Revision History
 * ================
 *
 * $Log: wrefresh.c $
 * Revision 1.39  1995/04/16  16:50:28  wwwutz
 * made CursesResetColor global
 *
 * Revision 1.38  1995/04/10  15:12:04  wwwutz
 * added CursesANSIColors for colormapping
 *
 * Revision 1.37  1994/06/18  22:44:36  WWWutz
 * fixed AnsiSeqs
 *
 * Revision 1.36  1994/06/11  17:12:15  WWWutz
 * rcsfile removed
 *
 * Revision 1.35  1994/05/25  22:50:26  WWWutz
 * works so far, still nno optimized enough
 *
 * Revision 1.34  1994/05/25  21:35:29  WWWutz
 * slightly optimizing now works
 *
 * Revision 1.31  1994/05/25  11:59:21  WWWutz
 * still no optimized
 * ,
 *
 * Revision 1.30  1994/04/10  15:08:43  WWWutz
 * added amms-defines
 * still under development!
 *
 * Revision 1.29  1994/02/28  14:52:42  WWWutz
 * complete rewrite of refresh()
 * now optimizes lines
 *
 * Revision 1.28  1994/02/23  16:01:54  WWWutz
 * removed _optline-routine
 *
 * Revision 1.27  1994/02/23  16:00:10  WWWutz
 * HEAVY OPTIMIZED Line-Printing
 *
 * Revision 1.25  1994/02/22  12:44:08  WWWutz
 * all PrintXXXX left out
 *
 * Revision 1.24  1994/02/22  00:43:12  WWWutz
 * del'ed old wrefresh
 *
 * Revision 1.23  1994/02/22  00:41:32  WWWutz
 * left out PrintXXXX heavyly optimized
 * DON'T fiddle with registers!
 *
 * Revision 1.22  1994/02/21  16:32:45	WWWutz
 * PrintCUST left out
 *
 * Revision 1.21  1994/02/20  14:30:37	WWWutz
 * slightly changes
 *
 * Revision 1.18  1994/02/17  18:27:58	WWWutz
 * fixed cursormovement
 *
 * Revision 1.17  1994/02/16  17:55:32	WWWutz
 * save old cursorposition to prevent moving without reason
 *
 * Revision 1.16  1994/02/15  20:17:02	WWWutz
 * Header removed
 *
 * Revision 1.15  1994/02/14  01:26:36	WWWutz
 * sending a reset for colour 7
 *
 * Revision 1.14  1994/02/13  22:06:16	WWWutz
 * fixed color-settings (color was only changed, when an attribute
 * was set. this is dumb.
 *
 * Revision 1.12  1994/01/26  02:10:08	WWWutz
 * added CursesDelay for debuggingpurposes
 *
 * Revision 1.11  1994/01/26  01:55:50	WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.10  1993/12/17  17:34:55	WWWutz
 * *** empty log message ***
 *
 * Revision 1.9	 92/06/21  01:14:13	 sie
 * Moved _clear=FALSE to after all lines have been refreshed.
 * 
 * Revision 1.8	 92/06/11  00:22:05	 sie
 * Now reflects cleared window to curscr.
 * 
 * Revision 1.7	 92/06/10  23:45:04	 sie
 * Added serial support.
 * 
 * Revision 1.6	 92/01/25  23:56:18	 sie
 * Now uses FontHeight and FontWidth.
 * 
 * Revision 1.5	 91/12/30  10:31:13	 sie
 * Removed LRLine and LRATTRS.
 * The speed increase caused by them was too insignificant.
 * 
 * Revision 1.4	 91/12/28  22:46:01	 sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.3	 91/12/28  14:01:40	 sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.2	 91/09/28  17:54:39	 sie
 * Only need to optimise lines that have been written to.
 * 
 * Revision 1.1	 91/09/07  11:52:07	 sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisBrasselPladde:SAS/src/curses/src/RCS/wrefresh.c 1.39 1995/04/16 16:50:28 wwwutz Exp wwwutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wrefresh.c $$Revision: 1.39 $";
#endif

/* last Attribute printed so far */

static unsigned long lastATTR;

#include <exec/types.h>
#include "acurses.h"
#ifdef ALYNX_DOC_STYLES
#include "native_roles.h"
#endif
#include <proto/graphics.h>
#include <dos.h>
#include <string.h>
#include <fcntl.h>

#ifdef DEBUGCONSOLE
FILE *dc = NULL;
#endif

static int lx,ly;

static int _optimise(
	register WINDOW *winptr,
	register struct lnel *lnel,
	register line)
{
  register i,len;
  register begx;
  register ibegx;
  register struct lnel *clnel;

  if (!lnel->Touched)
	return(0);

  clnel=&curscr->LnArry[line+winptr->_begy];
  begx=winptr->_begx;

  len=0;
  for(i=lnel->StartCol; i<=lnel->EndCol;i++) {
	ibegx=i+begx;
	if ((lnel->Line[i]  != clnel->Line[ibegx]) ||
	   (lnel->ATTRS[i] != clnel->ATTRS[ibegx])) {
	  len=i;
	  break;
	}
	lnel->StartCol++;
  }

  for(i=lnel->EndCol; i>=lnel->StartCol;i--) {
	ibegx=i+begx;
	if ((lnel->Line[i]  != clnel->Line[ibegx]) ||
	   (lnel->ATTRS[i] != clnel->ATTRS[ibegx])) {
	  len=i-len+1;
	  break;
	}
	lnel->EndCol--;
  }

  if (lnel->StartCol > lnel->EndCol)
	lnel->Touched = FALSE;
  return(len);
}

static int nextbeg(
	register length,
	register beg,
	register WINDOW *winptr,
	register struct lnel *lnel,
	register line)
{
  register i;
  register begx;
  register ibegx;
  register struct lnel *clnel;

  int tbeg=beg;

  clnel=&curscr->LnArry[line+winptr->_begy];
  begx=winptr->_begx;

  for(i=beg; i<=beg+length;i++) {
	ibegx=i+begx;
	if ((lnel->Line[i]  != clnel->Line[ibegx]) ||
	   (lnel->ATTRS[i] != clnel->ATTRS[ibegx])) {
	  tbeg=i;
	  break;
	}
	tbeg++;
  }
  if (tbeg>beg+length)
	tbeg=beg;
  return(tbeg);
}

static int printwhat(
	register length,
	register beg,
	register WINDOW *winptr,
	register struct lnel *lnel,
	register line
	)
{
  register i,len;
  register begx;
  register ibegx;


  len=length;
  for(i=beg; i<=beg+length;i++) {
	if (lnel->ATTRS[beg] != lnel->ATTRS[i]) {
	  len=i-beg;
	  break;
	}
  }
  if (len<length) {
    struct lnel *clnel=&curscr->LnArry[line+winptr->_begy];
	int tlen;
	begx=winptr->_begx;

	for(i=beg+len-1; i>beg;i--) {
		ibegx=i+begx;
		if ((lnel->ATTRS[i] != clnel->ATTRS[ibegx]) ||
			(lnel->Line [i] != clnel->Line [ibegx])) {
		  if (tlen=i-beg+1) len=tlen;
		  break;
		}
  	}
  }
  return(len);
}

static int nexteq(
	register length,
	register beg,
	register WINDOW *winptr,
	register struct lnel *lnel,
	register line)
{
  register i,len;
  register begx;
  register ibegx;
  register struct lnel *clnel;

  clnel=&curscr->LnArry[line+winptr->_begy];
  begx=winptr->_begx;

  len=length;
  for(i=beg+1; i<=beg+length;i++) {
	ibegx=i+begx;
	if ((lnel->Line[i]  == clnel->Line[ibegx]) &&
		(lnel->ATTRS[beg] == lnel->ATTRS[i]))  {
	  len=i-beg;
	  break;
	}
  }
  return(len);
}

static int skipLblanks(
	register length,
	register beg,
	register WINDOW *winptr,
	register struct lnel *lnel,
	register line)
{
  register i,nbeg;
  register begx;
  register ibegx;
  register struct lnel *clnel;

  clnel=&curscr->LnArry[line+winptr->_begy];
  begx=winptr->_begx;

  nbeg=beg;
  for(i=beg; i<=beg+length;i++) {
	ibegx=i+begx;
	if ((lnel->Line[i]  != clnel->Line[ibegx]) ||
	    (lnel->ATTRS[i] != clnel->ATTRS[ibegx])
		)  {
	  nbeg=i;
	  break;
	}
	nbeg++;
  }
  return(nbeg);
}


static void clr_curscr(
	register WINDOW *WinPtr)
{
	register i;
	register i_begy;
	register begx;
	register maxx;
	register struct lnel *lnel;

	maxx=WinPtr->_maxx+1;
	begx=WinPtr->_begx;

	for(i=0; i<=WinPtr->_maxy; i++) {
	  i_begy=i+WinPtr->_begy;
	  lnel=&curscr->LnArry[i_begy];
	  memset(&(lnel->Line[begx]), ' ',maxx);
	  memset(&(lnel->ATTRS[begx]), CursesResetColor[CursesType],maxx);
	}
}

#ifndef AMMSONLY
static void PrintCUST(
	register i,
	register j,
	register struct lnel *lnal,
	register WINDOW *WinPtr,
	register Line)

{
	register lnATTRS;
	unsigned long style;

	lnATTRS=lnal->ATTRS[j];
#ifdef ALYNX_DOC_STYLES
        /* Link, selection and editing feedback always take precedence. */
        if (lnATTRS & (A_EDIT | A_STANDOUT | A_LINK))
                lnATTRS &= ~A_CLRPART;
        if ((lnATTRS & (A_EDIT | A_LINK)) == (A_EDIT | A_LINK)) {
                if (lnATTRS & A_BOLD) {
                        SetAPen(RPort, NativeDocumentPens.prompt_fg);
                        SetBPen(RPort, NativeDocumentPens.prompt_bg);
                } else if (lnATTRS & A_STANDOUT) {
                        SetAPen(RPort, NativeDocumentPens.focus_fg);
                        SetBPen(RPort, NativeDocumentPens.focus_bg);
                } else {
                        SetAPen(RPort, NativeDocumentPens.field_fg);
                        SetBPen(RPort, NativeDocumentPens.field_bg);
                }
                lnATTRS = 0;
        } else
#endif

	if (lnATTRS & A_EDIT) {
		SetAPen(RPort, NativeEditTextPen);
		SetBPen(RPort, NativeEditPen);
#ifdef ALYNX_DOC_STYLES
        /* Ordinary links are underlined by PrintCUST itself. Explicit
         * underline on a link is reserved for the mouse preview. */
        } else if ((lnATTRS & (A_LINK | A_UNDERLINE | A_STANDOUT)) ==
                   (A_LINK | A_UNDERLINE)) {
                SetAPen(RPort, NativeDocumentPens.hover_fg);
                SetBPen(RPort, NativeDocumentPens.hover_bg);
        /* Lynx marks Find hits with bold, reverse and underline. */
        } else if ((lnATTRS & (A_LINK | A_STANDOUT | A_UNDERLINE | A_BOLD)) ==
                   (A_STANDOUT | A_UNDERLINE | A_BOLD) &&
                   NativeDocumentPens.match_fg != NativeDocumentPens.match_bg) {
                SetAPen(RPort, NativeDocumentPens.match_fg);
                SetBPen(RPort, NativeDocumentPens.match_bg);
        } else if ((lnATTRS & A_STANDOUT) && !(lnATTRS & A_LINK) &&
                   Line + WinPtr->_begy == NativeStatusRow()) {
                SetAPen(RPort, NativeDocumentPens.info_fg);
                SetBPen(RPort, NativeDocumentPens.info_bg);
#endif
	} else if (lnATTRS & A_STANDOUT) {
		SetAPen(RPort, NativeSelectTextPen);
		SetBPen(RPort, NativeSelectPen);
	} else {
		SetAPen(RPort, (lnATTRS & A_LINK) ? NativeLinkPen : NativeTextPen);
		SetBPen(RPort, NativeBackgroundPen);
#ifdef ALYNX_DOC_STYLES
                switch (lnATTRS & A_CLRPART) {
                case DOC_HEADING:
                        SetAPen(RPort, NativeDocumentPens.heading);
                        break;
                case DOC_CODE:
                case DOC_PRE:
                        SetAPen(RPort, NativeDocumentPens.code);
                        SetBPen(RPort, (lnATTRS & A_CLRPART) == DOC_PRE ?
                                NativeDocumentPens.pre_bg : NativeDocumentPens.inline_bg);
                        break;
                case DOC_QUOTE:
                        SetBPen(RPort, NativeDocumentPens.quote_bg);
                        /* fall through */
                case DOC_EM:
                        SetAPen(RPort, NativeDocumentPens.emphasis);
                        break;
                }
#endif
	}
	SetDrMd(RPort, JAM2);
	style = FS_NORMAL;
#ifdef ALYNX_DOC_STYLES
        if ((lnATTRS & A_CLRPART) == DOC_EM)
                style |= FSF_ITALIC;
        if ((lnATTRS & A_CLRPART) == DOC_STRONG ||
            (lnATTRS & A_CLRPART) == DOC_HEADING)
                style |= FSF_BOLD;
#endif
	if (lnATTRS & A_BOLD)
		style |= FSF_BOLD;
	if (lnATTRS & A_LINK)
		style &= ~FSF_BOLD;
	if (lnATTRS & (A_UNDERLINE | A_LINK))
		style |= FSF_UNDERLINED;
	NativeDrawText(TextOriginX + (j+WinPtr->_begx) * FontWidth,
		TextOriginY + FontBase + (Line+WinPtr->_begy) * FontHeight,
		&lnal->Line[j], i, style);
}
#endif

#ifndef AMMSONLY
static void PrintANSI(
	register i,
	register j,
	register struct lnel *lnal,
	register WINDOW *WinPtr)
{
	register lnATTRS;
	char Buffer[ANSIBUFSIZ];

	lnATTRS=lnal->ATTRS[j];

	if (lnATTRS != lastATTR) {
		if (lnATTRS & A_ATRPART) {
		  sprintf(Buffer, "\033[0;%d;40m", CursesANSIColors[(lnATTRS & A_CLRPART)]+30);
		  if (lnATTRS & A_BOLD)
			Buffer[2] = '1';
		  if (lnATTRS & A_UNDERLINE)
			Buffer[2] = '4';
		  if (lnATTRS & A_STANDOUT)
			Buffer[2] = '7';
		  write(1, Buffer, strlen(Buffer));
		} else
		if (lnATTRS & A_CLRPART) {
		  sprintf(Buffer, "\033[%dm", CursesANSIColors[(lnATTRS & A_CLRPART)]+30);
		  write(1, Buffer, strlen(Buffer));
		}
		lastATTR=lnATTRS;
	}
	write(1, &lnal->Line[j], i);
	if (lnATTRS == lastATTR) {
		if (lnATTRS & A_ATRPART) {
			write(1, "\033[0m", 4);
			lastATTR = CursesResetColor[CursesType];
		}
	}
	
}
#endif

static void PrintAMMS(
	register i,
	register j,
	register struct lnel *lnal,
	register WINDOW *WinPtr)
{
	register lnATTRS;
	char Buffer[200];

	lnATTRS=lnal->ATTRS[j];

	if (lnATTRS != lastATTR) {
		if (lnATTRS & A_ATRPART) {
		  if ((lnATTRS & A_CLRPART) == CursesResetColor[CursesType]) 
			sprintf(Buffer, ANSISEQ_RESET);
		  else
			sprintf(Buffer,ANSISEQ_FGCOL, (lnATTRS & A_CLRPART));
		  if (lnATTRS & A_BOLD)
					strcat(Buffer,ANSISEQ_BOLD);
		  if (lnATTRS & A_UNDERLINE)
					strcat(Buffer,ANSISEQ_ULINE);
		  if (lnATTRS & A_STANDOUT)
					strcat(Buffer,ANSISEQ_REVERS);
		  MBPrint(Buffer);
		} else
		if (lnATTRS & A_CLRPART) {
		  if ((lnATTRS & A_CLRPART) == CursesResetColor[CursesType]) 
			sprintf(Buffer, ANSISEQ_RESET);
		  else
			sprintf(Buffer, ANSISEQ_FGCOL, (lnATTRS & A_CLRPART));
		  MBPrint(Buffer);
		}
		lastATTR=lnATTRS;
	}
	strncpy(Buffer,&lnal->Line[j],i);
	Buffer[i] = '\0';
	MBPrint(Buffer);
	if (lnATTRS == lastATTR) {
		if (lnATTRS & A_ATRPART) {
		  MBPrint(ANSISEQ_RESET);
		  lastATTR = CursesResetColor[CursesType];
		}
	}
}

static void printthis(int tlen, int bp,WINDOW *WinPtr, struct lnel *lnal, int Line)
{
#ifdef DEBUGCONSOLE
		  fprintf(dc,"ptb:%2d(%c)|",bp,lnal->Line[bp]);
		  fprintf(dc,"pln:%2d|",tlen);
		  fprintf(dc,"\"%-.*s\"\n",tlen,&lnal->Line[bp]);
		  fflush(dc);
#endif
		  if (CursesType != CUST_CURSES) {
		   if ((ly!=Line+WinPtr->_begy)||(lx!=bp+WinPtr->_begx)) {
			switch (CursesType) {
#ifndef AMMSONLY
			  case ANSI_CURSES :
				ANSIMove(Line+WinPtr->_begy, bp+WinPtr->_begx);
				break;
#endif
			  case AMMS_CURSES :
				AMMSMove(Line+WinPtr->_begy, bp+WinPtr->_begx);
				break;
			}
		   }
		   ly=Line+WinPtr->_begy;lx=bp+WinPtr->_begx;
		  }

		  switch (CursesType) {
#ifndef AMMSONLY
			case CUST_CURSES :
				PrintCUST(tlen,bp,lnal,WinPtr,Line);
				break;
			case ANSI_CURSES :
				PrintANSI(tlen,bp,lnal,WinPtr);
				break;
#endif
			case AMMS_CURSES :
				PrintAMMS(tlen,bp,lnal,WinPtr);
				break;
		  }
		  if (CursesDelay) Delay(CursesDelay);
}


__regargs
wrefresh(WINDOW *WinPtr) 		/* A5 */
{
	register i;					/* D7 */
	register Line;				/* D5 */
	register struct lnel *lnal; /* A3 */


  i=0;

  if (WinPtr == curscr)
	clearok(WinPtr, TRUE);
  ZapCursor();

  /*
   *  It is possible for no printing since last refresh, but for
   *  a move to have been done...
   */

  lx=WinPtr->_curx + WinPtr->_begx; /* save current pos */
  ly=WinPtr->_cury + WinPtr->_begy;

#ifdef DEBUGCONSOLE
  if (!dc) {
	dc = fopen("CON:0/33//300/bla/AUTO/WAIT","w");
  }
#endif

  if (WinPtr->_flags & CWF_MOVED) {
	WinPtr->_flags &= ~CWF_MOVED;
	lx=ly=-1;
	CursorLine = WinPtr->_cury + WinPtr->_begy;
	CursorCol = WinPtr->_curx + WinPtr->_begx;
  }

  if (WinPtr->_clear) {
#ifndef AMMSONLY
	if (CursesType == CUST_CURSES) {
	  SetAPen(RPort, NativeBackgroundPen);
	  SetDrMd(RPort, JAM2);
	  RectFill(RPort, TextOriginX + WinPtr->_begx * FontWidth,
                          TextOriginY + WinPtr->_begy * FontHeight,
			  TextOriginX + (WinPtr->_begx + WinPtr->_maxx + 1) * FontWidth - 1,
			  TextOriginY + (WinPtr->_begy + WinPtr->_maxy + 1) * FontHeight - 1);
	} else
	if (CursesType == ANSI_CURSES) {
	  ANSIClearRect(WinPtr->_begy, WinPtr->_begx, WinPtr->_maxy+1, WinPtr->_maxx+1);
	  lx=ly=-1;
	} else
#endif
	if (CursesType == AMMS_CURSES) {
	  AMMSClearRect(WinPtr->_begy, WinPtr->_begx, WinPtr->_maxy+1, WinPtr->_maxx+1);
	  lx=ly=-1;
	}
	/* update curscr */
	clr_curscr(WinPtr);
  }
  if (CursesFlags & CFLAG_CURSOR) {
	CursorLine = WinPtr->_cury + WinPtr->_begy;
	CursorCol = WinPtr->_curx + WinPtr->_begx;
  }
  for(Line=0; Line<WinPtr->NLines; Line++) {
	int len;
	int olen;

	lnal=&WinPtr->LnArry[Line];

	chkabort(); /* Check if INTR */
	/* if we have cleared the screen then must refresh everything */
	if (WinPtr->_clear) {
	  lnal->Touched = TRUE;
	  lnal->StartCol = 0;
	  lnal->EndCol = WinPtr->_maxx;
	}

	olen=len=_optimise(WinPtr, lnal, Line);	/* don't refresh stuff that's already done */

	if (lnal->EndCol < lnal->StartCol) continue;

#ifdef DEBUGCONSOLE1
	{
	char Buffer[200];
	fprintf(dc,"Line:%2d S,E:%2d,%2d:\"%-.*s\"\n",
			Line,lnal->StartCol,lnal->EndCol,
			min(25,(lnal->EndCol+1)-lnal->StartCol),&lnal->Line[lnal->StartCol]);
	fflush(dc);
	for(i=0;i<=min(25,(lnal->EndCol+1)-lnal->StartCol);i++)
		Buffer[i]=(lnal->ATTRS[lnal->StartCol+i])+48;
	Buffer[--i]='\0';
	fprintf(dc,"                  \"%s\"\n",Buffer);
	fflush(dc);
	}
#endif

/* "if (lnal->Touched)" cutted here */

	if (lnal->Touched) {

	  UBYTE bp;

	  bp = lnal->StartCol;

#ifdef DEBUGCONSOLE
		  fprintf(dc,"bp:%2d(%c)|",bp,lnal->Line[bp]);
		  fprintf(dc,"len:%2d|",len);
	  
		  fprintf(dc,"\"%-.*s\"\n",len,&lnal->Line[bp]);
		  fflush(dc);
#endif

	  if (len>0) {
		do {
	  	  int tlen;
#ifdef ALYNX_DOC_STYLES
                  /* Topaz underlines depend on neighbouring descenders.
                   * Repaint the full link run even if a common prefix or
                   * suffix was trimmed by _optimise(). */
                  if (CursesType == CUST_CURSES &&
                      (lnal->ATTRS[bp] & (A_EDIT | A_LINK)) == A_LINK) {
                      int first = bp, end = bp + 1;
                      while (first && lnal->ATTRS[first - 1] == lnal->ATTRS[bp])
                          --first;
                      while (end <= WinPtr->_maxx && lnal->ATTRS[end] == lnal->ATTRS[bp])
                          ++end;
                      printthis(end - first, first, WinPtr, lnal, Line);
                      tlen = end - bp;
                      lx += tlen;
                      bp += tlen;
                      len -= tlen;
                      continue;
                  }
#endif
		  tlen=printwhat(len,bp,WinPtr,lnal,Line);
#ifdef DEBUGCONSOLE
		  fprintf(dc,"pwl:%2d|",tlen);
#endif
		  if (tlen==0) break;
		  if (tlen>1) {
			  int nlen;
			  nlen=nexteq(tlen,bp,WinPtr,lnal,Line);
#ifdef DEBUGCONSOLE
		  	 fprintf(dc,"nel:%2d|",nlen);
#endif
			  if ((nlen < tlen) && (nlen > 1))
				tlen=nlen;
		  }
		  printthis(tlen,bp,WinPtr,lnal,Line);
		  lx+=tlen;
		  bp+=tlen;
		  len-=tlen;
		  if (len>2) {
			int t=bp;
		  	bp=skipLblanks(len,bp,WinPtr,lnal,Line);
			if (bp-t>6)
				len=len-(bp-t);
			else
				bp=t;
		  }
		} while (len>0);
	  }
	  /*
	   *  Update the record of the current screen state.
	   */
	  if (WinPtr != curscr) {
		memcpy(&(curscr->LnArry[Line+WinPtr->_begy].Line[lnal->StartCol+WinPtr->_begx]),
			   &lnal->Line[lnal->StartCol], olen);
		memcpy(&(curscr->LnArry[Line+WinPtr->_begy].ATTRS[lnal->StartCol+WinPtr->_begx]),
			   &lnal->ATTRS[lnal->StartCol], olen);
	  }
	  lnal->Touched = FALSE;
	  lnal->StartCol = WinPtr->_maxx;
	  lnal->EndCol = 0;
	  
	}

  }
  DrawCursor();
  if (WinPtr->_clear)			/* Only on this refresh is it OK to clear */
	WinPtr->_clear = FALSE;
  return OK;
}

