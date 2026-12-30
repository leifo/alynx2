/* Included at the end of www_tcp.h. Native socket numbers belong to
 * bsdsocket.library, never to the SAS/C file descriptor table. */
#undef BOOL
#include <proto/bsdsocket.h>
#define BOOL BOOLEAN
#undef SOCKET_READ
#undef NETWRITE
#undef NETCLOSE
#undef IOCTL
#undef USE_FCNTL
#undef select
#define SOCKET_READ(s,b,l) recv((s),(char *)(b),(l),0)
#define NETWRITE(s,b,l) send((s),(char *)(b),(l),0)
#define NETCLOSE(s) CloseSocket(s)
#define IOCTL(s,c,a) IoctlSocket((s),(c),(char *)(a))
#define select(n,r,w,e,t) WaitSelect((n),(r),(w),(e),(t),NULL)
