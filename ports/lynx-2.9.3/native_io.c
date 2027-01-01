/* AmigaDOS/Exec calls stay out of the Lynx headers (BOOL, BYTE, etc.). */
#include "alynx_build.h"
#include "alynx_version.h"
#include <proto/dos.h>
#include <proto/exec.h>
#include <string.h>

/* A URL query is not an AmigaDOS file pattern. */
BOOL __expand_wildcard_args = FALSE;

/* The default pooled allocator hit an Exec memory-list alert in AROS
 * on HTTP transfers. Use clib2's supported slab allocator throughout. */
unsigned long __slab_max_size = 4096;

const char ALynxVersion[] = "\0$VER: " ALYNX_RELEASE " (" ALYNX_AMIGA_DATE ")" ALYNX_SUFFIX " Lynx 2.9.3";

int napms(int ms)
{
    if (ms > 0)
        Delay(((unsigned long)ms + 19) / 20);
    return 0;
}

/* Return a clib2 path for an existing AmigaDOS object, including assigns. */
int NativePath(const char *name, char *out, int size)
{
    struct Process *process = (struct Process *) FindTask(NULL);
    APTR old = process->pr_WindowPtr;
    BPTR lock;
    char *colon;
    int ok;

    process->pr_WindowPtr = (APTR)-1;
    lock = Lock(name, ACCESS_READ);
    process->pr_WindowPtr = old;
    if (!lock)
        return 0;
    ok = NameFromLock(lock, out + 1, size - 1);
    UnLock(lock);
    if (!ok || !(colon = strchr(out + 1, ':')))
        return 0;
    out[0] = '/';
    *colon = '/';
    return 1;
}
