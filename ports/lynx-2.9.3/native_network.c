/* The clib2 libnet.a socket_init_exit.o constructor would abort before
 * main() on an offline Amiga. Supply its two globals here instead, keeping
 * clib2's normal file descriptors, select and socket functions. */
#include "native_network.h"
#include <errno.h>
#include <exec/execbase.h>
#include <strings.h>
#include <proto/exec.h>
#include <utility/tagitem.h>
#include <libraries/bsdsocket.h>

struct Library *__SocketBase;
int h_errno;
#define BSDSOCKET_BASE_NAME __SocketBase
#include <proto/bsdsocket.h>
extern void __close_all_files(void);

int NativeHasTLSCPU(void)
{
    return (SysBase->AttnFlags & AFF_68020) != 0;
}

int NativeCanUseHome(const char *url)
{
    return url && *url && (NativeHasTLSCPU() || strncasecmp(url, "https:", 6) != 0);
}

int NativeNetworkActive(void)
{
    return __SocketBase != NULL;
}

int NativeNetworkOpen(void)
{
    struct TagItem tags[] = {
        { SBTM_SETVAL(SBTC_ERRNOLONGPTR), (ULONG)&errno },
        { SBTM_SETVAL(SBTC_HERRNOLONGPTR), (ULONG)&h_errno },
        { SBTM_SETVAL(SBTC_BREAKMASK), SIGBREAKF_CTRL_C },
        { SBTM_SETVAL(SBTC_LOGTAGPTR), (ULONG)"ALynx" },
        { TAG_DONE, 0 }
    };
    if (!__SocketBase) {
        __SocketBase = OpenLibrary("bsdsocket.library", 3);
        if (__SocketBase && SocketBaseTagList(tags)) {
            CloseLibrary(__SocketBase);
            __SocketBase = NULL;
        }
    }
    return NativeNetworkActive();
}

/* Same exit priority as clib2's socket destructor. AmiSSL atexit handlers
 * run first. Close descriptors while the underlying stack is still valid. */
asm(".stabs \"___EXIT_LIST__\",22,0,0,_NativeNetworkClose");
asm(".stabs \"___EXIT_LIST__\",20,0,0,4");
void NativeNetworkClose(void)
{
    if (__SocketBase) {
        struct TagItem tags[] = {
            { SBTM_SETVAL(SBTC_BREAKMASK), 0 }, { TAG_DONE, 0 }
        };
        SocketBaseTagList(tags);
        __close_all_files();
        CloseLibrary(__SocketBase);
        __SocketBase = NULL;
    }
}
