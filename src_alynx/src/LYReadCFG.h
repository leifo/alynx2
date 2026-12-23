
#ifndef LYREADCFG_H
#define LYREADCFG_H

#ifndef LYSTRUCTS_H
#include "LYStructs.h"
#endif /* LYSTRUCTS_H */

extern void read_cfg PARAMS((char *cfg_filename));
extern BOOLEAN have_read_cfg;

#if defined(AMIGA) && defined(ALYNX_GCC_COMPAT_H)
/* Keep the complete directive within read_cfg's 499-byte input lines. */
#define LY_HOMEPAGE_SIZE 489
extern int LYSaveHomepage(const char *url);
#endif

#endif /* LYREADCFG_H */

