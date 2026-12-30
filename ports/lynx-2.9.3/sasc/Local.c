/* Local document viewer test only. Do not link this into the network build. */
#ifndef ALYNX_LOCAL
#error Local.c is only for the local viewer
#endif
#include <native_network.h>
#include <native_xfd.h>
#include <HTUtils.h>
#include <HTTCP.h>
#include <string.h>
int NativeHasTLSCPU(void) { return 0; }
int NativeCanUseHome(const char *url) { (void)url; return 0; }
int NativeNetworkActive(void) { return 0; }
int NativeNetworkOpen(void) { return 0; }
const char *HTHostName(void) { return "localhost"; }
BOOLEAN LYCheckHostByName(char *host)
{
    return host && !strcasecomp(host, "localhost");
}
/* The authentication utility still references NETREAD. Fail closed. */
int HTDoRead(int fd, void *buf, unsigned length)
{
    (void)fd;
    (void)buf;
    (void)length;
    return -1;
}
long NativeXFDRead(const char *path, int node, char **data, const char **error)
{
    (void)path;
    (void)node;
    *data = NULL;
    *error = NULL;
    return 0;
}
void NativeXFDFree(void) {}
int lynx_nsl_status = -1;

#include <HTParse.h>
#include <HTAlert.h>
#include <HTTP.h>
#include <HTFTP.h>
int HTfileSortMethod = FILE_BY_NAME;
#include "LocalURL.inc"
