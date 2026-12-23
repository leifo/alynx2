/* libnix runs its stack allocation hook before main(), and restores the
 * caller's stack at exit. Keep a generous minimum for the TLS build.
 * These are tested starting points, not measured worst-case requirements. */
#include "compat.h"
#include <exec/tasks.h>

#ifdef ALYNX_AMISSL
unsigned long __stack = 256UL * 1024UL;
#else
unsigned long __stack = 64UL * 1024UL;
#endif

int alynx_stack_check(void)
{
    struct Task *task = FindTask(NULL);
    unsigned long lower = (unsigned long)task->tc_SPLower;
    unsigned long upper = (unsigned long)task->tc_SPUpper;
    unsigned long sp = (unsigned long)&task;

    /* Fail explicitly if the startup hook is absent or bounds are invalid. */
    if (upper <= lower || upper - lower < __stack ||
        sp < lower || sp >= upper) {
        fprintf(stderr, "ALynx: insufficient or invalid stack. Try Stack %lu.\n",
                __stack);
        return 0;
    }
    return 1;
}
