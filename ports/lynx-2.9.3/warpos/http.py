from pathlib import Path
def edit(file,*changes):
 p=Path('ALynxSC12')/file
 s=p.read_text('latin1')
 for a,b in changes:
  assert a in s,a
  s=s.replace(a,b)
 p.write_text(s,'latin1')
edit('inc/native_lynx.h', ('#define ALYNX_NATIVE_LYNX_H', '#define ALYNX_NATIVE_LYNX_H\n#define ALYNX_PPC_BOOKMARKS 1'))
edit('www/HTFormat.c',('#ifndef ALYNX_LOCAL','#if 1 /* PPC HTTP */'))
edit('www/HTAccess.c',('#ifdef ALYNX_LOCAL\n    HTRegisterProtocol(&HTFile);','#ifdef ALYNX_LOCAL\n    HTRegisterProtocol(&HTFile);\n    HTRegisterProtocol(&HTTP);\n    HTRegisterProtocol(&HTTPS);'))
edit('www/www_tcp.h',('#endif /* TCP_H */','#ifdef WOS_SOCKETS\n#include <wosnet.h>\n#endif\n#endif /* TCP_H */'))
edit('www/HTTCP.c',('soc_in->sin_family = AF_INET;', 'soc_in->sin_len = sizeof(*soc_in);\n    soc_in->sin_family = AF_INET;'),('if (fildes <= 0) {','if (fildes < 0 || fildes >= FD_SETSIZE) {'),('if (*s == -1) {','if (*s >= FD_SETSIZE) { CloseSocket(*s); *s = -1; }\n    if (*s == -1) {'))
edit('inc/native_network.c',('#include <libraries/bsdsocket.h>','''#define SBTM_SETVAL(n) (TAG_USER|((n)<<1)|1)
#define SBTC_ERRNOLONGPTR 24
#define SBTC_HERRNOLONGPTR 25
#define SBTC_BREAKMASK 1
#define SBTC_LOGTAGPTR 11'''),('#include <proto/bsdsocket.h>','long SocketBaseTagList(struct TagItem *);'),('return (SysBase->AttnFlags & AFF_68020) != 0;', 'return 0;'))
edit('inc/alynx_version.h',('ALynx 2 PPC Local','ALynx 2 PPC HTTP'))
s=Path('ALynxSC12/inc/Local.c').read_text()
s=s[s.index('#include <native_network'):s.index('int NativeHasTLSCPU')] + s[s.index('long NativeXFDRead'):s.index('int lynx_nsl_status')] + '\n#include <HTFTP.h>\nint HTfileSortMethod = FILE_BY_NAME;\n'+Path('ALynxSC12/inc/LocalURL.inc').read_text().split('strip_userid(char *host, int parse_only)')[-1].split('#ifndef HAVE_ATOLL')[-1].split('#endif')[0]
Path('port/noftp.c').write_text(s)
edit('inc/native_network.c',('#include <errno.h>','#include <errno.h>\n#include <dos/dos.h>'))
edit('www/HTTCP.c',('#if defined(UNIX) && !defined(__BEOS__)\n    if (fildes == 0)', '#if 0 /* Amiga sockets have an independent descriptor table */\n    if (fildes == 0)'))
edit('inc/alynx_version.h',('ALynxLocalPPC ', 'ALynxPPC '))
edit('src/LYMain.c',('ALynx 2 PPC Local /','ALynx 2 PPC HTTP /'))
edit('ui/native_ui.c',('PowerPC 604 - local documents only','PowerPC 604 - HTTP only, no TLS'))
