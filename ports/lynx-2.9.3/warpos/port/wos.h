#define __stdargs
#define __regargs
#define __offsetof(T,F) ((unsigned long)&(((T*)0)->F))
#define __reg(x)
char *strdup(const char *);
