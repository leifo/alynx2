#ifndef WOSNET
#define WOSNET
/* IPv4 ABI for Amiga bsdsocket.library, big-endian */
struct sockaddr_in {unsigned char sin_len,sin_family; unsigned short sin_port; struct {unsigned long s_addr;} sin_addr; char sin_zero[8];};
struct sockaddr {unsigned char len,family;char data[14];};
typedef union {struct sockaddr_in soc_in;struct sockaddr soc_address;} LY_SOCKADDR;
typedef struct sockaddr_in SockA;
struct hostent {char *h_name,**h_aliases;long h_addrtype,h_length;char **h_addr_list;};
typedef char check_socket[(sizeof(SockA)==16 && sizeof(struct hostent)==20)?1:-1];
struct timeval {long tv_sec,tv_usec;};
typedef struct {unsigned long bits[32];} fd_set;
#define FD_ZERO(x) memset((x),0,sizeof(fd_set))
#define FD_SET(n,x) ((x)->bits[(n)>>5]|=1UL<<((n)&31))
#define FD_ISSET(n,x) ((x)->bits[(n)>>5]&(1UL<<((n)&31)))
#define FD_SETSIZE 1024
#define SOCKADDR_OF(v) ((struct sockaddr *)&(v))
#define htons(x) ((unsigned short)(x))
#define ntohs(x) htons(x)
#define htonl(x) ((unsigned long)(x))
#define ntohl(x) htonl(x)
#define AF_INET 2
#define SOCK_STREAM 1
#define IPPROTO_TCP 6
#define FIONBIO 0x8004667eUL
#define MAXHOSTNAMELEN 128
#undef HAVE_INET_ATON
extern int h_errno;
struct hostent *gethostbyname(const char *);
int gethostname(char *,int);
unsigned long inet_addr(const char *);
int socket(int,int,int);
int connect(int,const struct sockaddr *,int);
int recv(int,void *,int,int);
int send(int,const void *,int,int);
int WaitSelect(int,void *,void *,void *,struct timeval *,void *);
int IoctlSocket(int,unsigned long,void *);
int CloseSocket(int);
#undef SOCKET_READ
#undef NETWRITE
#undef NETCLOSE
#undef IOCTL
#undef USE_FCNTL
#undef select
#define SOCKET_READ(s,b,l) recv((s),(b),(l),0)
#define NETWRITE(s,b,l) send((s),(b),(l),0)
#define NETCLOSE(s) CloseSocket(s)
#define IOCTL(s,c,a) IoctlSocket((s),(c),(a))
#define select(n,r,w,e,t) WaitSelect((n),(r),(w),(e),(t),NULL)
#endif
