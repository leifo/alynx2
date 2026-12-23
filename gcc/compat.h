#ifndef ALYNX_GCC_COMPAT_H
#define ALYNX_GCC_COMPAT_H
/* SAS/C used a precompiled global symbol table; GCC needs declarations. */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <pwd.h>
#include <grp.h>
#include <unistd.h>
#include <dirent.h>
#include <exec/types.h>
#include <exec/libraries.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/utility.h>
#include <clib/alib_protos.h>
/* Amiga platform helpers originally seen via the SAS/C GST. */
void REQoff(void);
void REQon(void);
void curses_setcolors(void);
void Amiga_setstdout(void);
void Amiga_resetstdout(void);
int filenameaintsecure(char *);
int adddir(char *, char *);
char *LYstrncpy(char *, char *, int);
void chkabort(void);
int alynx_stack_check(void);
int HTDoConnect(const char *, char *, int, int *);
int HTDoRead(int, void *, unsigned);
int HTCheckForInterrupt(void);
char *HTLoadedDocumentURL(void);
#ifndef __regargs
#define __regargs
#endif
#undef __far
#define __far
#endif
