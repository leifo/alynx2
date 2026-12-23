/* -*-C-*-
 *
 *
 * Filename : setbaudrate.c
 *
 * Author   : Peter Marquardt
 *
 * Date     : Fri Jan 14 02:14:37 1994
 *
 * Desc     : Return username
 *
 *
 * Revision History
 * ================
 *
 * $Log: _setbaudrate.c $
 * Revision 1.1  1994/06/01  11:25:57  WWWutz
 * Initial revision
 *
 *
 */

/*
static char *rcsid = "$Header: WutzisSuperPladde:SAS/src/curses/src/RCS/_setbaudrate.c 1.1 1994/06/01 11:25:57 WWWutz Exp WWWutz $";
*/
static char *rcsid = "$RCSfile: _setbaudrate.c $";

#include "acurses.h"

__regargs
void setbaudrate(long bd)
{
	BaudRate=bd;
}
