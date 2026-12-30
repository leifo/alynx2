/* Only for the isolated HTChunk test. Never on the browser include path. */
#ifndef HTUTILS_H
#define HTUTILS_H 1
#include <stdlib.h>
#include <string.h>
typedef int BOOL;
#define CTRACE(args) ((void)0)
#define UCH(c) ((unsigned char)(c))
#define TRUE 1
#define FALSE 0
#define typecallocn(t,n) ((t *)calloc((n), sizeof(t)))
#define typecalloc(t) typecallocn(t,1)
#define typeRealloc(t,p,n) ((t *)realloc((p), (n) * sizeof(t)))
#define FREE(p) do { free(p); (p) = NULL; } while (0)
#define MemCpy memcpy
#define TOASCII(c) (c)
#define outofmem(file,msg) exit(20)
#endif
