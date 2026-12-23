#if !defined(AMIGA_AS225) && !defined(__GNUC__)
#include <proto/usergroup.h>
#include <clib/usergroup_protos.h>
#include <libraries/usergroup.h>
#elif defined(AMIGA_AS225)
#include <ss/socket.h>
#endif
#include <clib/exec_protos.h>
#include <dos/dosextens.h>
#include "stdlib.h"
#include "errno.h"
#include "version.h"

#include "HTString.h"

#ifdef AMIGA_REXX
#include "rexx_lynx.h"
#endif

#ifndef ALYNX_GCC_COMPAT_H
CHARVERSTAG
#ifdef AMIGA_AS225
" (AS225)"			/* AmigaDOS-versionstring */
#endif
;
#endif

char *DOWNLOAD_DIR = NULL;	/* filedir where to put download saves */

#ifndef ALYNX_GCC_COMPAT_H
long __stack = 10000L;		/* bump stack */
#endif /* GCC minimum is defined in gcc/stack.c. */

void REQon(void);
void REQoff(void);

#if !defined(AMIGA_AS225) && !defined(__GNUC__)
struct Library *UserGroupBase = NULL;
#endif

#ifdef AMIGA_AS225
struct Library *SockBase = NULL;  
#endif

#ifdef AMIGA_REXX
struct Library *RexxSysBase = NULL;
struct RexxHost *myhost = NULL;
static char *rexxportname = NULL;
#endif

/*************************************************************************/
/*                         void amiga_quit(void)                         */
/*************************************************************************/

void amiga_quit(void)
{
  REQon();
#ifdef AMIGA_REXX
  if (myhost) CloseDownARexxHost (myhost);
  if (RexxSysBase) CloseLibrary (RexxSysBase);
#endif

#ifdef AMIGA_AS225
  if (SockBase) {
    cleanup_sockets();
    CloseLibrary(SockBase);  
  }
#elif !defined(__GNUC__)
  if (UserGroupBase) CloseLibrary(UserGroupBase);
#endif
}

/*************************************************************************/
/*                         void amiga_init(void)                         */
/*************************************************************************/

void amiga_init(void)
{
  atexit(amiga_quit);
#ifdef AMIGA_AS225
  if ((SockBase = OpenLibrary("inet:libs/socket.library",4))== NULL) exit(10);
  setup_sockets(5,&errno);
#elif !defined(__GNUC__)
  REQoff();
  if ((UserGroupBase=OpenLibrary(USERGROUPNAME, 1))== NULL) {
	if ((UserGroupBase=OpenLibrary("usergroup.library", 1))== NULL) {
		REQon();
		fprintf(stderr,"can't find/open usergroup.library\n");
		exit(11);
	}
  }
  REQon();
#endif

#ifdef AMIGA_REXX
  if (!(RexxSysBase = OpenLibrary ("rexxsyslib.library", 35))) exit (12);
  if (!(myhost = SetupARexxHost (rexxportname, NULL))) exit(13);
#endif

}

#ifdef AMIGA_REXX
void callrexx(void)
{
  ARexxDispatch (myhost);
}
#endif

/*************************************************************************/
/*                           #ifndef __GNUC__
long getpid(void)                           */
/*************************************************************************/

#ifndef __GNUC__
long getpid(void)
{
  return ((long)FindTask(NULL));
}
#endif

/*************************************************************************/
/*                      void curses_setcolors(void)                      */
/*************************************************************************/

void curses_setcolors(void)
{
  extern char CursesANSIColors[16];
  char VarBuf[255];
  int i;
  char c;

  if((i=GetVar("CURSESANSICOLORS",VarBuf,sizeof(VarBuf),0))!=-1) {
	if (i >= 8) {
		for (i=0;i<=7; i++) {
			c = *(VarBuf+i) - '0';
			if ((c>=0) && (c<=7)) {
				CursesANSIColors[i] = c; 
			}
		}
	}
  }
#ifdef AMIGA_REXX
  stdscr->SigBit = myhost->port->mp_SigBit;
#endif
}

#define ANSI_CURSES 1
extern int CursesType;

/*************************************************************************/
/*                     void Amiga_resetstdout(void)                      */
/*************************************************************************/

void Amiga_resetstdout(void)
{
	if (CursesType == ANSI_CURSES) write(1,"\033[>1h",5);
}

/*************************************************************************/
/*                      void Amiga_setstdout(void)                       */
/*************************************************************************/

void Amiga_setstdout(void)
{
	if (CursesType == ANSI_CURSES) write(1,"\033[>1l",5);
}

/*************************************************************************/
/*                 int renameXdev(char *from, char *to)                  */
/*************************************************************************/

int renameXdev(char *from, char *to)
{
    int r   = 0;
    unsigned char buffer[512];
    FILE *infh,*outfh;

    if ((infh  = fopen(from, "rb"))==NULL) return -1;
    if ((outfh = fopen(to, "wb"))==NULL) {
	fclose(infh);
	return -1;
    }
    while ((r = fread(buffer,1,sizeof(buffer),infh)) > 0 )
	if (fwrite(buffer,1,r,outfh) != r) break;

    fclose(infh);
    fclose(outfh);

    r=(ferror(infh)||ferror(outfh))?-1:0;
    remove(from);
    return r;
}

/*************************************************************************/
/*                   int filenameaintsecure(char *old)                   */
/*************************************************************************/
/*
 * Delete funny chars in a filename
 */

int filenameaintsecure(char *old)
{
    char *fn = old;
    if (fn) {
	while(*fn) {
	    switch(*fn) {
		case '>':
		case '<':
		case '`':
		case ';':
		case ' ':
		case '"':
		case '\'':
			return TRUE;
			break;
	    }
	    fn++;
	}
    }
    return FALSE;
}

/*************************************************************************/
/*                   int adddir(char *file, char *dir)                   */
/*************************************************************************/

/* achtung AddPart is buggy unter 2.0 ! */

int adddir(char *file, char *dir)
{
  char buf[256];
  LYstrncpy(buf,dir,255); // HIT Mon Jul 17 18:00:15 1995
  AddPart(buf,FilePart(file),256); // HIT Mon Jul 17 17:59:50 1995
  strcpy(file,buf);
  return TRUE;
}


/*************************************************************************/
/*                           void REQoff(void)                           */
/*************************************************************************/
static struct Window *winsave;

void REQoff(void)
{
  struct Process *t;

  if (t=(struct Process *)FindTask(0)) {
    winsave=t->pr_WindowPtr;
    t->pr_WindowPtr = (struct Window *)-1L;
  }
}

/*************************************************************************/
/*                           void REQon(void)                            */
/*************************************************************************/

void REQon(void)
{
  struct Process *t;

  if ((winsave != (struct Window *)-1L) && (t=(struct Process *)FindTask(0))) {
    t->pr_WindowPtr = winsave;
    winsave = (struct Window *)-1L;
  }
}

/*************************************************************************/
/*                   void remove_garbage(char *string)                   */
/*************************************************************************/

void remove_garbage(char *string)
{
  char *ns = string;
  char *s = string;
  if (string) {
    while (*s) {
      switch (*s) {
	case '\n':
	case '\t':
	case '\r':
	  break;
	default:
	  *ns = *s;
	  ns++;	
      }
      s++;
    }
  }
  *ns = '\0';
}

/*************************************************************************/
/*                      int FileExists(char *name)                       */
/*************************************************************************/

int FileExists(char *name)
{
  BPTR lck = 0;
  if (lck = Lock(name,ACCESS_READ)) {
    UnLock(lck);
    return TRUE;
  }
  return FALSE;
}

/*************************************************************************/
/*            #ifndef __GNUC__
int readlink(char *file, char *buf, int buflen)            */
/*************************************************************************/


#ifndef __GNUC__
int readlink(char *file, char *buf, int buflen)
{
  BPTR lock;
  struct FileLock *fl;
  char buffer[200];
  int len = 0;

  lock = Lock(file, SHARED_LOCK);

  if (fl = (struct FileLock *)(lock << 2)) {
    if (ReadLink(fl->fl_Task, lock, file, buffer,200))
      len = stccpy(buf,buffer,buflen-1);
  }
  if (lock) UnLock(lock);
  return(len);
}
#endif


/*************************************************************************/
/*             Convert Un*x style pathnames to Amiga OS ones             */
/*************************************************************************/
/*                  char *__amigapath(const char *path)                  */
/*************************************************************************/

char *__amigapath(const char *path)
{ 
  static char *s1=NULL;
  char *s2,*s3;
  int c;

  if(s1!=NULL)
    free(s1);

  s1=strdup(path);

  if(s1==NULL) {
    errno=ENOMEM;
    return NULL;
  }
  
  s3=s2=s1; /* Replace multiple following '/' by single ones */
  do {
    if(*s2=='/')
      while(s2[1]=='/')
        s2++;
    *s3++=*s2;
  } while(*s2++);

  s3=s2=s1; /* Remove single dots '.' as directory names */
  c=1;
  do {
    while(c&&s2[0]=='.'&&(s2[1]=='/'||s2[1]=='\0')) {
      s2++;
      if(*s2=='/')
        s2++;
    }
    *s3++=*s2;
    c=0;
    if(*s2=='/')
      c=1;
  } while(*s2++);
  
  s3=s2=s1; /* Remove double dots '..' as directory names */
  c=1;
  do {
    if(c&&s2[0]=='.'&&s2[1]=='.') {
      if(s2[2]=='/')
        s2+=2; 
      else 
      if(s2[2]=='\0') {
        *s3++='/';
        s2+=2;
      }
    }
    *s3++=*s2;
    c=0;
    if(*s2=='/')
      c=1;
  } while(*s2++);

#if 0
  /* Convert names beginning with '/' */
  if(*s1=='/') {
    s3=s2=s1;
    s2++;
    if(*s2=='/'||*s2=='\0') /* The root directory */
      return "SYS:";
    while(*s2!='/'&&*s2!='\0')
      *s3++=*s2++;
    *s3++=':';
    if(*s2=='/')
      s2++;

    do
      *s3++=*s2;
    while(*s2++);
  }
#endif
  return s1;
}

/* PUBLIC							HTVMS_wwwName()
**		CONVERTS Amiga Name into WWW Name 
** ON ENTRY:
**	amiganame		AMiga file specification (NO NODE)
**
** ON EXIT:
**	returns 	www file specification
**
** EXAMPLES:
**	vmsname				wwwname
**	DISK$USER 			disk$user
**	DISK$USER: 			/disk$user/
**	DISK$USER:[DUNS] 		/disk$user/duns
**	DISK$USER:[DUNS.ECHO] 		/disk$user/duns/echo
**	[DUNS] 				duns
**	[DUNS.ECHO] 			duns/echo
**	[DUNS.ECHO.-.TRANS] 		duns/echo/../trans
**	[DUNS.ECHO.--.TRANS] 		duns/echo/../../trans
**	[.DUNS] 			duns
**	[.DUNS.ECHO] 			duns/echo
**	[.DUNS.ECHO]TEST.COM 		duns/echo/test.com 
**	TEST.COM 			test.com
*******************************************************************
**	amiganame			wwwname
**	src 				src
**	work:	 			/work/
**	work:src 			/work/src
**	work:src/ 			/work/src/
**	src/	 			src/
**	src/lynx 			src/lynx
**	src//lynx	 		src/../lynx
**	src///lynx			src/../../lynx
**	:				/
**	
*/
PUBLIC char * HTamiga_wwwName ARGS1(
	char *, amiganame)
{
static char wwwname[256];
char *src, *dst;
int dir;

   dst = wwwname;
   src = amiganame;
   dir = 0;
   if (strchr(src,':')) *(dst++) = '/';
   for ( ; *src != '\0' ; src++)
   {
      switch(*src)
      {
         case ':': *(dst++) = '/';
		   break;
         case '/': if (dir == 1) {
			*(dst++) = '.';
			*(dst++) = '.';
			*(dst++) = '/';
			dir = 0;
		   }
		   else {
			*(dst++) = '/';
		   	dir = 1;
		   }
		   break;
         default:  if (dir == 1) dir = 0;
                   *(dst++) = *src; 
                   break;
      }
   }
   *(dst++) = '\0';
   return(wwwname);
}


/* PUBLIC							HTVMS_name()
**		CONVERTS WWW name into a VMS name
** ON ENTRY:
**	nn		Node Name (optional)
**	fn		WWW file name
**
** ON EXIT:
**	returns 	vms file specification
**
** Bug:	Returns pointer to static -- non-reentrant
*/
PUBLIC char * HTamiga_name ARGS1(
	CONST char *, fn)
{
static char amiganame[256];
const char *src; char *dst;
int ass;

   dst = amiganame;
   src = fn;
   ass = 0;
   if (!fn) return "";
   if (*fn == '/') {
      ass = 1;
      src++;
   }
   for ( ; *src != '\0' ; src++)
   {
      switch(*src)
      {
         case '/': if (ass == 1) {
			*(dst++) = ':';
			ass = 0;
		   }
		   break;
         case '.': if (*(src+1) == '.') {
			if (*(src+2) == '/')
			*(dst++) = ':';
			ass = 0;
		   }
		   break;
         default:  *(dst++) = *src; 
                   break;
      }
   }
   if (ass == 1)
	*(dst++) = ':';
   *(dst++) = '\0';
   return(amiganame);
}
