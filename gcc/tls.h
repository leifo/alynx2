#ifndef ALYNX_TLS_H
#define ALYNX_TLS_H
/* Private AmiSSL transport for the HTTP protocol engine. */
typedef struct ALynxTLS ALynxTLS;
ALynxTLS *alynx_tls_connect(int fd, const char *host);
int alynx_tls_read(void *transport, void *buffer, unsigned size);
int alynx_tls_write(ALynxTLS *transport, const void *buffer, unsigned size);
void alynx_tls_close(ALynxTLS *transport);
#endif
