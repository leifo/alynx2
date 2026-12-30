#ifndef ALYNX_NATIVE_NETWORK_H
#define ALYNX_NATIVE_NETWORK_H
#define NATIVE_HTTPS_CPU_ERROR "HTTPS requires a 68020 or newer and AmiSSL 6.2."
int NativeHasTLSCPU(void);
int NativeCanUseHome(const char *url);
int NativeNetworkOpen(void);
int NativeNetworkActive(void);
#endif
