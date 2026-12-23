#include "compat.h"
/* libnix's Ctrl-C handling is also used when the native Curses window polls. */
extern void __chkabort(void);
void chkabort(void) { __chkabort(); }
