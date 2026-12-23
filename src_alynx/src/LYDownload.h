
#ifndef LYDOWNLOAD_H
#define LYDOWNLOAD_H

#ifndef LYSTRUCTS_H
#include "LYStructs.h"
#endif /* LYSTRUCTS_H */

extern BOOLEAN LYDownload PARAMS((char *line));
extern int LYdownload_options PARAMS((char **newfile, char *data_file));
#if defined(AMIGA) && defined(ALYNX_GCC_COMPAT_H)
extern void LYAddDownloadDir(const char *drawer);
#endif

#define DOWNLOAD_OPTIONS_TITLE "Lynx Download Options"

#endif /* LYDOWNLOAD_H */

