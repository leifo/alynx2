#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <signal.h>
#include <proto/exec.h>
#include <proto/dos.h>
#define UtilityBase __UtilityBase
#include <proto/utility.h>
#include <clib/alib_protos.h>
#undef __regargs
#define __regargs
#define ALYNX_293 1
extern void __check_abort(void);
#define chkabort __check_abort
