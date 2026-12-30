#undef __regargs
#define __regargs
#undef BOOL
#include_next <curses.h>
#define BOOL BOOLEAN
#undef bool
int napms(int);
#define KEY_LL 0515
