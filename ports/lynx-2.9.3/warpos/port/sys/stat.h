#ifndef WOS_STAT
#define WOS_STAT
#include <sys/types.h>
struct stat {long st_dev,st_ino,st_mode,st_nlink,st_uid,st_gid,st_size; time_t st_atime,st_mtime,st_ctime;};
#define S_IFMT 0170000
#define S_IFREG 0100000
#define S_IFDIR 0040000
#define S_ISDIR(m) (((m)&S_IFMT)==S_IFDIR)
#define S_ISREG(m) (((m)&S_IFMT)==S_IFREG)
int stat(const char *,struct stat *);
int fstat(int,struct stat *);
#endif
