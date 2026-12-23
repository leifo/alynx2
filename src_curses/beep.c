/* -*-C-*-
 *
 *
 * Filename : beep.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Friday 23rd August 1991.
 *
 * Desc     : Produce a audiable sound.
 *
 * Revision History
 * ================
 *
 * $Log: beep.c $
 * Revision 1.6  1994/06/18  18:15:23  WWWutz
 * removed MBSendChar
 *
 * Revision 1.5  1994/06/12  20:07:08  WWWutz
 * header removed
 *
 * Revision 1.4  1994/01/26  01:55:50  WWWutz
 * AMMSONLY Defines
 *
 * Revision 1.3  1993/12/17  18:16:00  WWWutz
 * *** empty log message ***
 *
 * Revision 1.2  92/06/10  23:44:19  sie
 * Added serial support.
 * 
 * Revision 1.1  91/09/07  11:39:58  sie
 * Initial revision
 * 
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/beep.c 1.6 1994/06/18 18:15:23 WWWutz Exp WWWutz $";
*/
#ifndef AMMSONLY
static char *rcsid = "$RCSfile: beep.c $";
#endif

#include <fcntl.h>
#include "acurses.h"

__regargs
beep(void)
{
#ifndef AMMSONLY
  struct IOAudio *AIOptr;
  struct MsgPort *port;
  UBYTE whichannel[] = { 1, 2, 4, 8 };
  ULONG device;
  BYTE *sound_data;
#endif

  if(!(CursesFlags & CFLAG_INITSCR))  /* Haven't called initscr() */
    return ERR;
  
#ifndef AMMSONLY 
  if(CursesType == CUST_CURSES) {
    AIOptr = (struct IOAudio *) AllocMem(sizeof(struct IOAudio), MEMF_CHIP|MEMF_PUBLIC);
    if(!AIOptr)
      CleanExit(1);
    
    port = (struct MsgPort *)CreatePort(0, 0);
    if(!port) {
      FreeMem((APTR)AIOptr, sizeof(struct IOAudio));
      return ERR;
    }
    
    AIOptr->ioa_Request.io_Message.mn_ReplyPort = port;
    AIOptr->ioa_Request.io_Message.mn_Node.ln_Pri = 0;
    AIOptr->ioa_Request.io_Command = ADCMD_ALLOCATE;
    AIOptr->ioa_Request.io_Flags = ADIOF_NOWAIT;
    AIOptr->ioa_AllocKey = 0;
    AIOptr->ioa_Data = whichannel;
    AIOptr->ioa_Length = sizeof(whichannel);
    
    device = OpenDevice("audio.device", 0L, (struct IORequest *)AIOptr, 0L);
    if(device) {
      printf("Curses beep() - Can't open Audio Device\n");
      FreeMem((APTR)AIOptr, sizeof(struct IOAudio));
      return ERR;
    }
    
    sound_data = (BYTE *) AllocMem(SOUNDLENGTH, MEMF_CHIP|MEMF_PUBLIC);
    if(!sound_data) {
      FreeMem((APTR)AIOptr, sizeof(struct IOAudio));
      return ERR;
    }
    
    sound_data[0]=127;
    sound_data[1]=-127;
    
    AIOptr->ioa_Request.io_Message.mn_ReplyPort = port;
    AIOptr->ioa_Request.io_Command = CMD_WRITE;
    AIOptr->ioa_Request.io_Flags = ADIOF_PERVOL;
    AIOptr->ioa_Data = (UBYTE *)sound_data;
    AIOptr->ioa_Cycles = 200;
    AIOptr->ioa_Length = SOUNDLENGTH;
    AIOptr->ioa_Period = 2000;
    AIOptr->ioa_Volume = 64;
    
    BeginIO((struct IORequest *)AIOptr);
    WaitIO((struct IORequest *)AIOptr);
    
    FreeMem((APTR)sound_data, SOUNDLENGTH);
    DeletePort(port);
    CloseDevice((struct IORequest *)AIOptr);
    FreeMem((APTR)AIOptr, sizeof(struct IOAudio));
  } else if(CursesType == ANSI_CURSES) {
    write(1, "\007", 1);
  } else
#endif
  if(CursesType == AMMS_CURSES) {
    AMMSFlash();
  }

}
