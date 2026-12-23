/*
 * $Header: WutzisSuperPladde:SAS/src/curses/src/RCS/curses.h,v 1.12 1994/02/10 11:42:22 WWWutz Exp WWWutz $
 *
 *    Author  : Simon J Raybould.    (sie@fulcrum.bt.co.uk).
 *
 *    Date    : 16th Feb 1990
 *
 *    Desc    : Header file for my AMIGA CURSES package.
 *              This should be included instead of stdio.h, this will
 *              include stdio.h for you.
 *
 *
 * $Log: curses.h $
 * Revision 1.12  1994/02/10  11:42:22  WWWutz
 * push/popattrs(win)-makros added
 * expandend win-struct with attrs_save-field
 *
 * Revision 1.11  92/06/20  10:58:39  sie
 * Removed CreatWindow prototype.
 * 
 * Revision 1.10  92/06/20  10:55:57  sie
 * removed prototype for _setcursestype()
 * 
 * Revision 1.9  92/06/10  23:44:32  sie
 * Added serial support.
 * 
 * Revision 1.8  92/01/25  23:52:19  sie
 * defines for some more unsupported keys.
 * 
 * Revision 1.7  91/12/30  10:31:27  sie
 * Removed LRLine and LRATTRS.
 * The speed increase caused by them was too insignificant.
 * 
 * Revision 1.6  91/12/28  22:43:40  sie
 * changed attrs to UBYTE from short + some tidying up.
 * 
 * Revision 1.5  91/12/28  14:03:02  sie
 * Removed WinStat.
 * Renamed LineElement as lnel.
 * 
 * Revision 1.4  91/12/27  10:01:32  sie
 * Added some more key defines.
 * 
 * Revision 1.3  91/09/07  11:54:52  sie
 * V2.00 curses library.
 * 
 * Revision 1.2  91/08/23  21:38:21  sie
 * Port to GNU C.
 * 
 * Revision 1.1  91/02/05  21:19:07  sie
 * Initial revision
 * 
 *
 */

#ifndef CURSES_H
#define CURSES_H

#ifndef stdin			/* May be a better way to do this !! */
#include <stdio.h>
#endif

#include <exec/types.h>		/* for prototypes & TRUE&FALSE */

#define ERR      -1
#define OK        0


/*
 *    Macros
 */

#define addch(c)                   waddch(stdscr, (c))
#define addstr(str)                waddstr(stdscr, (str))
#define attrset(attr)              wattrset(stdscr, (attr))
#define attron(attr)               wattron(stdscr, (attr))
#define attroff(attr)              wattroff(stdscr, (attr))
#define clear()                    wclear(stdscr)
#define clrtoeol()                 wclrtoeol(stdscr)
#define clrtobot()                 wclrtobot(stdscr)
#define crmode()                   cbreak()
#define delch()                    wdelch(stdscr)
#define deleteln()                 wdeleteln(stdscr)
#define erase()                    werase(stdscr)
#define inch()                     winch(stdscr)
#define insch(c)                   winsch(stdscr, (c))
#define insertln()                 winsertln(stdscr)
#define getch()                    wgetch(stdscr)
#define getstr(ptr)                wgetstr(stdscr, (ptr))
#define getyx(win,y,x)             ((y) = getcury(win), (x) = getcurx(win))
#define getbegyx(win,y,x)          ((y) = getbegy(win), (x) = getbegx(win))
#define getmaxyx(win,y,x)          ((y) = getmaxy(win), (x) = getmaxx(win))
#define getparyx(win,y,x)          ((y) = getpary(win), (x) = getparx(win))
#define getcury(win)               ((win)->_cury)
#define getcurx(win)               ((win)->_curx)
#define getbegy(win)               ((win)->_begy)
#define getbegx(win)               ((win)->_begx)
#define getmaxy(win)               ((win)->_maxy)
#define getmaxx(win)               ((win)->_maxx)
#define getpary(win)               ((win)->_pary)
#define getparx(win)               ((win)->_parx)
#define getbkgd(win)               ((win)->_bkgd)
#define getattrs(win)              ((win)->_attrs)
#define pushattrs(win)             ((win)->_attrs_save = (win)->_attrs)
#define popattrs(win)              ((win)->_attrs = (win)->_attrs_save)
#define move(line, col)            wmove(stdscr, (line), (col))
#define mvdelch(y, x)              (move((y), (x)), delch())
#define mvwdelch(win, y, x)        (wmove((win),(y),(x)),wdelch((win)))
#define mvgetch(y, x)              (move((y), (x)), getch())
#define mvwgetch(win, y, x)        (wmove((win),(y),(x)),wgetch((win)))
#define mvgetstr(y, x, ptr)        (move((y), (x)), getstr((ptr)))
#define mvwgetstr(win, y, x, ptr)  (wmove((win), (y), (x)), \
                                     wgetstr((win), (ptr)))
#define mvinsch(y, x, c)           (move((y), (x)), insch((c)))
#define mvwinsch(win, y, x, c)     (wmove((win), (y), (x)), \
                                     winsch((win), (c)))
#define mvinch(y, x)               (move((y), (x)), inch())
#define mvwinch(win, y, x)         (wmove((win), (y), (x)),winch((win)))
#define mvaddch(y, x, c)           (move((y), (x)), addch((c)))
#define mvwaddch(win, y, x, c)     (wmove((win), (y), (x)), \
                                     waddch((win), (c)))
#define mvaddstr(y, x, str)        (move((y), (x)), addstr((str)))
#define mvwaddstr(win, y, x, str)  (wmove((win), (y), (x)), \
                                     waddstr((win), (str)))

#define nocrmode()                 nocbreak()
#define noraw()                    nocbreak()
#define raw()                      cbreak()
#define refresh()                  wrefresh(stdscr)
#define noutrefresh()              wnoutrefresh(stdscr)
#define setscrreg(top, bottom)     wsetscrreg(stdscr, (top), (bottom))
#define standend()                 wstandend(stdscr)
#define standout()                 wstandout(stdscr)

/*
 *    NON STANDARD MACROS
 */

#define pencolour(n)    wpencolour(stdscr, (n))

/*
 *    Colours
 */

#define COLOR_BLACK     0
#define COLOR_WHITE     1
#define COLOR_YELLOW    2
#define COLOR_BLUE      3
#define COLOR_MAGENTA   4
#define COLOR_CYAN      5
#define COLOR_RED       6
#define COLOR_GREEN     7


/*
 *    Video Attributes.
 */

#define A_NORMAL      0000
#define A_STANDOUT    0010
#define A_UNDERLINE   0020
#define A_BOLD        0040
#define A_LINK        0100  /* native display */
#define A_EDIT        0200  /* native display */

#define A_REVERSE     A_STANDOUT
#define A_BLINK       A_NORMAL	/* NOT SUPPORTED */
#define A_DIM         A_NORMAL	/* NOT SUPPORTED */
#define _STANDOUT     A_STANDOUT /* for compatibility with old curses */

#define A_CLRPART     0007
#define A_ATRPART     0770

#define bool    char

struct _win_st {
  UBYTE _cury, _curx;
  UBYTE _maxy, _maxx;
  UBYTE _begy, _begx;
  UBYTE _flags;
  UBYTE _attrs;
  UBYTE _attrs_save;
  bool _clear;			/* T=clear on next refresh */
  bool _scroll;
  bool _nodelay;		/* T=don't wait for tty input */
  struct _win_st *ParentWin;
  UBYTE ScrollTop;
  UBYTE ScrollBot;
  UBYTE SigBit;			/* Signal to wait for when set */
  struct lnel {
    bool Touched;		/* This line needs refreshing */
    char *Line;			/* Actual text */
    UBYTE *ATTRS;		/* Attributes */
    UBYTE StartCol;
    UBYTE EndCol;
  } *LnArry;
  UBYTE NLines;
};

typedef struct _win_st  WINDOW;
extern WINDOW *stdscr, *curscr;
extern int LINES, COLS, DEPTH;


/*
 * Special keys.
 */

#define KEY_BACKSPACE   0010	/* backspace */
#define KEY_DC          0177	/* Delete character */
#define KEY_DOWN        0400	/* The down arrow key */
#define KEY_UP          0401	/* The up arrow key */
#define KEY_LEFT        0402	/* The left arrow key */
#define KEY_RIGHT       0403	/* The right arrow key */
#define KEY_HELP        0404	/* Help Key */
#define KEY_F0          0405	/* Function keys */
#define KEY_F(n)        (KEY_F0+(n))
#define KEY_SIGNAL		0500	/* Key emulated on Sigrec */
/*
 * Keys not on Amiga keyboard
 */
#define KEY_IL		0501    /* Not supported */
#define KEY_DL		0502    /* Not supported */
#define KEY_CLEAR	0503    /* Not supported */
#define KEY_IC		0504    /* Not supported */
#define KEY_EIC		0505    /* Not supported */
#define KEY_HOME	0506    /* Not supported */
#define KEY_B2		0507    /* Not supported */
#define KEY_NPAGE	0510    /* Not supported */
#define KEY_PPAGE	0511    /* Not supported */
#define KEY_UNDO	0512    /* Not supported */
#define KEY_END		0514    /* End of document */

/*
 * Prototypes.
 */

__regargs int initscr(void);
#ifndef AMMSONLY
__regargs int AnsiConsoleActive(void);
__regargs int AnsiRefit(int fit_width, int *width_held);
#endif
__regargs int endwin(void);
__regargs int init_color(WORD n, UWORD r, UWORD g, UWORD b);
__regargs int start_color(void);
__regargs int has_colors(void);
__regargs int waddstr(WINDOW *WinPtr, char *Str);
__regargs int waddch(WINDOW *WinPtr, char c);
__regargs int winsch(WINDOW *WinPtr, char c);
__regargs int wdelch(WINDOW *WinPtr);
__regargs int wclear(WINDOW *WinPtr);
__regargs int werase(WINDOW *WinPtr);
__regargs int clearok(WINDOW *WinPtr, int flag);
__regargs int wclrtoeol(WINDOW *WinPtr);
__regargs int wclrtobot(WINDOW *WinPtr);
__regargs int flushinp(void);
__regargs int wgetch(WINDOW *WinPtr);
__regargs int wgetstr(WINDOW *WinPtr, char *ptr);
__regargs int winch(WINDOW *WinPtr);
__regargs int wmove(WINDOW *WinPtr, short Line, short Col);
__regargs int mvcur(int CurLine, int CurCol, int NewLine, int NewCol);
__regargs int printw(char *fmt, ...);
__regargs int wprintw(WINDOW *WinPtr, char *fmt, ...);
__regargs int mvprintw(short Line, short Col, char *fmt, ...);
__regargs int mvwprintw(WINDOW *WinPtr, short Line, short Col, char *fmt, ...);
__regargs int wrefresh(WINDOW *WinPtr);
__regargs int scanw(char *fmt, ...);
__regargs int wscanw(WINDOW *WinPtr, char *fmt, ...);
__regargs int mvscanw(short Line, short Col, char *fmt, ...);
__regargs int mvwscanw(WINDOW *WinPtr, short Line, short Col, char *fmt, ...);
__regargs int wstandout(WINDOW *WinPtr);
__regargs int wstandend(WINDOW *WinPtr);
__regargs int wattrset(WINDOW *WinPtr, UBYTE attr);
__regargs int wattron(WINDOW *WinPtr, UBYTE attr);
__regargs int wattroff(WINDOW *WinPtr, UBYTE attr);
__regargs int cbreak(void);
__regargs int nocbreak(void);
__regargs int idlok(WINDOW *WinPtr, int flag);
__regargs int winsertln(WINDOW *WinPtr);
__regargs int wdeleteln(WINDOW *WinPtr);
__regargs int nodelay(WINDOW *WinPtr, int flag);
__regargs int echo(void);
__regargs int noecho(void);
__regargs int keypad(WINDOW *WinPtr, char flag);
__regargs int beep(void);
__regargs int flash(void);
__regargs int leaveok(WINDOW *WinPtr, int flag);
__regargs int resetty(void);
__regargs int savetty(void);
__regargs int resetterm(void);
__regargs int fixterm(void);
__regargs int saveterm(void);
__regargs int baudrate(void);
__regargs int nl(void);
__regargs int nonl(void);
__regargs int box(WINDOW *WinPtr, char vert, char hor);
__regargs WINDOW *subwin(WINDOW *Orig,
	       unsigned int NLines,
	       unsigned int NCols,
               unsigned int StartLine,
               unsigned int StartCol);
__regargs WINDOW *newwin(unsigned int NLines,
               unsigned int NCols,
               unsigned int StartLine,
               unsigned int StartCol);
__regargs int touchwin(WINDOW *WinPtr);
__regargs int delwin(WINDOW *WinPtr);
__regargs int mvwin(WINDOW *WinPtr, short NewLine, short NewCol);
__regargs int scroll(WINDOW *WinPtr);
__regargs int wsetscrreg(WINDOW *WinPtr, short top, short bottom);
__regargs int scrollok(WINDOW *WinPtr, int flag);
__regargs int wnoutrefresh(WINDOW *WinPtr);
__regargs int doupdate(void);
__regargs int wsetsignal(WINDOW *WinPtr, UBYTE *signum);
__regargs int wfreesignal(WINDOW *WinPtr, UBYTE *signum);

#endif /* CURSES_H */
