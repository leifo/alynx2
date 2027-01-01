/* Only the API used by native_io.c, with no OS inline macros. */
typedef unsigned long BPTR;
typedef int BOOL;
typedef void *APTR;
#define FALSE 0
#define ACCESS_READ (-2)
BPTR Lock(const char *, long);
int NameFromLock(BPTR, char *, long);
void UnLock(BPTR);
void Delay(unsigned long);
