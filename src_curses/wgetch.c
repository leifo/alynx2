/* -*-C-*-
 *
 *
 * Filename : wgetch.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Read a character.
 *
 *
 * Revision History
 * ================
 *
 * $Log: wgetch.c $
 * Revision 1.14  1994/06/11  17:14:40  WWWutz
 * rcsfile removed
 *
 * Revision 1.13  1994/06/11  13:15:40  WWWutz
 * var gotsig lost
 *
 * Revision 1.12  1994/06/02  12:43:16  WWWutz
 * added chkabort() at getcharsig
 *
 * Revision 1.11  1994/05/31  20:46:11  WWWutz
 * fixed sigbit-handling
 *
 * Revision 1.10  1994/05/28  15:55:01  WWWutz
 * first signastuff added on CUST
 *
 * Revision 1.9  1994/05/26  09:07:16  WWWutz
 * header removed
 *
 * Revision 1.8  1994/02/20  13:58:40  WWWutz
 * added chkabort();
 *
 * Revision 1.7  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.6  1993/12/17  17:35:29  WWWutz
 * *** empty log message ***
 *
 * Revision 1.4  92/06/10  23:44:59  sie
 * Added serial support.
 * 
 * Revision 1.3  91/12/28  22:45:46  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.2  91/12/27  10:02:38  sie
 * Attempted to speed up wgetch a bit.
 * 
 * Revision 1.1  91/09/07  11:50:10  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/wgetch.c 1.14 1994/06/11 17:14:40 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: wgetch.c $$Revision: 1.14 $";
#endif

#include <fcntl.h>
#include "acurses.h"
#include "native_appicon.h"

__regargs
wgetch(WINDOW *WinPtr)
{
#ifndef AMMSONLY
  static unsigned char buffer[RAWBUFSIZ];
  bool GotSig = FALSE;
  int Class, i;
  struct IntuiMessage *Message;
  static struct InputEvent ievent = { NULL, IECLASS_RAWKEY, 0, 0, 0 };
#endif

  char c;

  
  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
#ifndef AMMSONLY
  if(CursesType == CUST_CURSES) {
    if(GetchBufPos < GetchNChars)  /* If we still have some chars then return next */
      return (int)buffer[GetchBufPos++];

    /* Else read a new buffer */
    GetchBufPos = GetchNChars = 0;
	while(!GetchNChars) {

      chkabort(); /* Check if INTR */
      if (!WinPtr->_nodelay && NativeHasAction())
          return KEY_NATIVE_ACTION;
      /* Get message if there is one already queued */
      Message = NativeGetMessage();
      if(!Message) {
		/* Nuffin yet */
		if(WinPtr->_nodelay)  /* If non-blocking return ERR */
		  return ERR;
		else {    /* Wait for character */
		  ULONG mask;
		  ULONG rmask;
		  mask = (1UL << CursesWindow->UserPort->mp_SigBit) | NativeAppIconSignal();
		  if (WinPtr->SigBit != 255)
			mask |= 1<<WinPtr->SigBit;
		  rmask = Wait(mask);
		  if ((WinPtr->SigBit != 255) && (rmask & (1<<WinPtr->SigBit))) {
			GotSig=TRUE;
		  }
		  Message = NativeGetMessage();
		}
      }
	  if(!Message) {  /* Try again */
		if (GotSig) {
			return(KEY_SIGNAL);
	  	}
		continue;
      }

      Class = Message->Class;
      switch(Class) {
       case RAWKEY:
            if (NativeWheelKey(Message->Code)) {
                NativeReplyMessage(Message);
                break;
            }
            i = NativeShiftKey(Message->Code, Message->Qualifier);
            if (!i)
                i = NativeNumpadKey(Message->Code, Message->Qualifier);
            if (i) {
                NativeReplyMessage(Message);
                return i;
            }
	    GetchBufPos = 0;
		ievent.ie_Code = Message->Code;
		ievent.ie_Qualifier = Message->Qualifier;
		ievent.ie_position.ie_addr = Message->IAddress ? *((APTR*)Message->IAddress) : NULL;
		i = RawKeyConvert(&ievent, buffer, RAWBUFSIZ, NULL);
		NativeReplyMessage(Message);
		GetchNChars = i > 0 ? i : 0;
		if(!GetchNChars)  /* If no characters then try again */
		  break;
		if(CursesFlags & CFLAG_ECHO)
		  for(i=0; i<GetchNChars; i++)
		    DoEcho(WinPtr, buffer[i]);
		/* Translate ANSI sequence if keypad set to TRUE */
		if(CursesFlags & CFLAG_KEYPAD) {
		  /* An unknown key sequence is not EOF. */
		  switch(GetchNChars) {
		  case 1:
		    GetchNChars = 0;  /* Translation will use up all chars */
			if (GotSig) return(KEY_SIGNAL);
		    if((CursesFlags & CFLAG_NLCR) && (buffer[0] == '\r'))
		      return (int)'\n';
		    return (int)*buffer;
		  case 2:    /* ARROW KEY */
		    GetchNChars = 0;  /* Translation will use up all chars */
			if (GotSig) return(KEY_SIGNAL);
		    if(buffer[0] != 155)
		      continue;
		    switch(buffer[1]) {
		    case 'A':
		      return KEY_UP;
		    case 'B':
		      return KEY_DOWN;
		    case 'C':
		      return KEY_RIGHT;
		    case 'D':
		      return KEY_LEFT;
		    default:
		      continue;
		    }
		  case 3:    /* FUNCTION KEY */
		    GetchNChars = 0;  /* Translation will use up all chars */
			if (GotSig) return(KEY_SIGNAL);
		    if(buffer[0] != 155)
		      continue;
		    if(buffer[2] != 126)
		      continue;
		    if(buffer[1] == 63)
		      return KEY_HELP;
		    if(buffer[1] < '0' || buffer[1] > '9')
		      continue;
		    return KEY_F0 + (buffer[1] - 47);  /* KEY_F(1) = F1 */
		  default:
		    GetchNChars = 0;  /* Translation will use up all chars */
			if (GotSig) return(KEY_SIGNAL);
		    continue;
		} /* switch(GetchNChars)... */
	  } /* if(CursesFlags & CFLAG_KEYPAD)... */
	  break;
      default:
                NativeProcessMessage(Message);
                NativeReplyMessage(Message);
		break;
      } /* switch(Class)... */
    } /* while(!GetNChars)... */

    if((CursesFlags & CFLAG_NLCR) && (buffer[GetchBufPos] == '\r')) {
      GetchBufPos++;
	  if (GotSig) return(KEY_SIGNAL);
      return (int)'\n';
    }
 	if (GotSig) {
		GetchBufPos++;
		return(KEY_SIGNAL);
	}

    return (int)buffer[GetchBufPos++];

  } else if(CursesType == ANSI_CURSES) {
    if((WinPtr->_nodelay) && (!WaitForChar(ifh, 10000L)))
      return ERR;		/* if nodelay and no char ready */
    read(0, &c, 1);
    if(CursesFlags & CFLAG_ECHO)
      DoEcho(WinPtr, c);
    if((CursesFlags & CFLAG_NLCR) && (c == '\r'))
      return (int)'\n';

    if(c == ESC && WaitForChar(ifh, 10000L)) { /* if ESC wait for [ */
      read(0, &c, 1);
      if(CursesFlags & CFLAG_ECHO)
	DoEcho(WinPtr, c);
      if(c != '[')
	return -1;
    } else if((unsigned char)c != 0x9b)	/* if not ESC of 9b then return */
      return (int)c;

    /* Got CSI, wait for rest */
    if(!WaitForChar(ifh, 10000L))
      return -1;
    read(0, &c, 1);
    if(CursesFlags & CFLAG_ECHO)
      DoEcho(WinPtr, c);

    if(CursesFlags & CFLAG_KEYPAD) {
      switch(c) {
      case 'A':
	return KEY_UP;
      case 'B':
	return KEY_DOWN;
      case 'C':
	return KEY_RIGHT;
      case 'D':
	return KEY_LEFT;
      default:
	return -1;
      }      
    }
  } else 
#endif
  if(CursesType == AMMS_CURSES) {
#ifdef __GNUC__
    return ERR;
#else
    if(WinPtr->_nodelay) {
	  if (MBSGetChar(&c)<0) {
		chkabort(); /* Check if INTR */
        return ERR;		/* if nodelay and no char ready */
	  }
	} else {
		int ci;
		if (WinPtr->SigBit != 255) {
		  	ci = MBgetchsig(WinPtr->SigBit);
			if (ci==KEY_SIGNAL) {
				chkabort();
				return(KEY_SIGNAL);
			}
			c = (char) ci;
		}
		else {
	      c = MBgetch();
		}
	  chkabort(); /* Check if INTR */
	}

    if(CursesFlags & CFLAG_ECHO)
      DoEcho(WinPtr, c);

    if((CursesFlags & CFLAG_NLCR) && (c == '\r'))
      return (int)'\n';

    if(CursesFlags & CFLAG_KEYPAD) {
      switch(c) {
      case TEXT_CURSORUP:
	return KEY_UP;
      case TEXT_CURSORDOWN:
	return KEY_DOWN;
      case TEXT_CURSORRIGHT:
	return KEY_RIGHT;
      case TEXT_CURSORLEFT:
	return KEY_LEFT;
      default:
	return c;
      }      
    }
    return c;
#endif
  }
}
