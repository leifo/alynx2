/* -*-C-*-
 *
 *
 * Filename : _ansi.c
 *
 * Author   : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 * Date     : Thursday 28th May 1992.
 *
 * Desc     : ANSI support for curses.
 *
 *
 * Revision History
 * ================
 *
 * $Log: _ansi.c $
 * Revision 1.6  1994/03/01  11:45:18  WWWutz
 * changed coords from in to UBYTE
 *
 * Revision 1.5  1994/02/16  15:03:27  WWWutz
 * Header removed
 *
 * Revision 1.4  1994/02/10  12:27:05  WWWutz
 * outdefined ANSI-Stuff for AMMSONLY
 *
 * Revision 1.3  1993/12/17  17:34:10  WWWutz
 * *** empty log message ***
 *
 * Revision 1.2  1993/12/16  18:50:45  WWWutz
 * fixed prototypes
 *
 * Revision 1.1  1993/12/16  17:39:51  WWWutz
 * Initial revision
 *
 * Revision 1.1  92/06/10  23:46:04  sie
 * Initial revision
 * 
 *
 */

#include <libraries/dosextens.h>
#include <errno.h>
#include <exec/memory.h>
#include <fcntl.h>
#include "acurses.h"

#ifndef AMMSONLY

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/_ansi.c 1.6 1994/03/01 11:45:18 WWWutz Exp WWWutz $";
*/
static char *rcsid = "$RCSfile: _ansi.c $";

static long send_packet(struct MsgPort *, long, long [], long);

__regargs
void
ANSIClear()
{
  char *clrstr = "\033[H\033[J";
  write(1, clrstr, 6);
}

__regargs
void
ANSIMove(UBYTE line, UBYTE col)
{
  char buf[30];
  
  sprintf(buf, "\033[%d;%dH", line+1, col+1);
  write(1, buf, strlen(buf));
}

__regargs
void
ANSIFlash(void)
{
  write(1, "\007", 1);
}

__regargs
void
ANSIClearRect(UBYTE line, UBYTE col, UBYTE height, UBYTE  width)
{
  char buf[BUFSIZ], *ptr;
  UBYTE i;
  
  if(!line && !col && height>=LINES-1 && width>=COLS-1) {
    ANSIClear();
    return;
  }
  if(!(ptr = malloc(width+1)))	/* 1 for the NULL */
    return;
  memset(ptr, ' ', width);
  ptr[width] = '\0';		/* terminate  */
  for(i=line; i<line+height; i++) {
    sprintf(buf, "\033[%d;%dH%s", i+1, col+1, ptr);
    write(1, buf, strlen(buf));
  }
  free(ptr);
}


/*
 *
 * Author   : Chuck McManis.
 *
 * Date     : 18th June 1987.
 *
 * Desc     : These are routines for setting a given stream to RawMode or
 *            CanonMode mode on the Amiga.
 *
 */

/*
 * Function RawMode() - Convert the specified File Handle to 'RawMode' mode. This
 * only works on TTY's and essentially keeps DOS from translating keys for
 * you.
 */

__regargs
long
RawMode(BPTR afh)
{
    struct MsgPort *mp;		/* The File Handle message port */
    long            Arg[1], res;

    mp = ((struct FileHandle *) (BADDR(afh)))->fh_Type;
    Arg[0] = -1L;
    res = send_packet(mp, ACTION_SCREEN_MODE, Arg, 1);
    if (res == 0) {
		errno = ENXIO;
		return (-1);
    }
    return (0);
}

/*
 * Function - CanonMode() this function returns the designate file pointer to
 * it's normal, wait for a <CR> mode. This is exactly like RawMode() except that
 * it sends a 0 to the console to make it back into a CON: from a RAWMODE: 
 */

__regargs
long
CanonMode(BPTR afh)
{
    struct MsgPort *mp;		/* The File Handle message port */
    long            Arg[1], res;

    mp = ((struct FileHandle *) (BADDR(afh)))->fh_Type;
    Arg[0] = 0L;
    res = send_packet(mp, ACTION_SCREEN_MODE, Arg, 1);
    if (res == 0) {
		errno = ENXIO;
		return (-1);
    }
    return (0);
}

/*
 * send_packet() - written by Phil Lindsay, Carolyn Scheppner, and Andy
 * Finkel. This function will send a packet of the given type to the Message
 * Port supplied. 
 */

static long
send_packet(pid, action, args, nargs)
    struct MsgPort *pid;	/* process indentifier ... (handlers message
				 * port ) */
    long            action,	/* packet type ... (what you want handler to
				 * do )   */
                    args[],	/* a pointer to a argument list */
                    nargs;	/* number of arguments in list  */
{
    struct MsgPort *replyport;
    struct StandardPacket *packet;

    long            count, *pargs, res1;

    replyport = (struct MsgPort *) CreatePort(NULL, 0);
    if (!replyport)
	return (0);

    /* Allocate space for a packet, make it public and clear it */
    packet = (struct StandardPacket *)
	AllocMem((long) sizeof(struct StandardPacket),
		 MEMF_PUBLIC | MEMF_CLEAR);
    if (!packet) {
	DeletePort(replyport);
	return (0);
    }
    packet->sp_Msg.mn_Node.ln_Name = (char *) &(packet->sp_Pkt);
    packet->sp_Pkt.dp_Link = &(packet->sp_Msg);
    packet->sp_Pkt.dp_Port = replyport;
    packet->sp_Pkt.dp_Type = action;

    /* copy the args into the packet */
    pargs = &(packet->sp_Pkt.dp_Arg1);	/* address of first argument */
    for (count = 0; count < nargs; count++)
	pargs[count] = args[count];

    PutMsg(pid, (struct Message *)packet);	/* send packet */

    WaitPort(replyport);
    GetMsg(replyport);

    res1 = packet->sp_Pkt.dp_Res1;

    FreeMem(packet, (long) sizeof(struct StandardPacket));
    DeletePort(replyport);

    return (res1);
}
#else
#pragma msg 105 ignore
#endif

