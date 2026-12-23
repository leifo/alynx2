#include "tls.h"
#include <utility/tagitem.h>
#include <proto/amisslmaster.h>
#include <proto/amissl.h>
#include <libraries/amisslmaster.h>
#include <libraries/amissl.h>
#include <amissl/amissl.h>
#include <inline/bsdsocket.h>
#include "HTUtils.h"
#include "HTAlert.h"

/* libnix opens the socket base. Never open a second socket namespace. */
extern struct Library *SocketBase;
struct Library *AmiSSLMasterBase, *AmiSSLBase, *AmiSSLExtBase;
struct ALynxTLS {
    SSL_CTX *context;
    SSL *ssl;
    int fd;
    int connected;
};
static int initialized;

static void tls_cleanup(void)
{
    if (initialized) CloseAmiSSL();
    initialized = 0;
    AmiSSLBase = AmiSSLExtBase = NULL;
    if (AmiSSLMasterBase) CloseLibrary(AmiSSLMasterBase);
    AmiSSLMasterBase = NULL;
}

static int tls_init(void)
{
    struct TagItem tags[] = {
        { AmiSSL_UsesOpenSSLStructs, FALSE },
        { AmiSSL_GetAmiSSLBase, (ULONG)&AmiSSLBase },
        { AmiSSL_GetAmiSSLExtBase, (ULONG)&AmiSSLExtBase },
        { AmiSSL_SocketBase, (ULONG)SocketBase },
        { AmiSSL_ErrNoPtr, (ULONG)&errno },
        { TAG_DONE, 0 }
    };
    if (initialized) return 1;
    if (!SocketBase) return 0;
    AmiSSLMasterBase = OpenLibrary("amisslmaster.library", AMISSLMASTER_MIN_VERSION);
    if (!AmiSSLMasterBase) {
        HTAlert("AmiSSL is not installed. HTTPS requires AmiSSL.");
        return 0;
    }
    if (OpenAmiSSLTagList(AMISSL_CURRENT_VERSION, tags) != 0) {
        HTAlert("Cannot open the required AmiSSL version.");
        tls_cleanup();
        return 0;
    }
    initialized = 1;
    if (!OPENSSL_init_ssl(0, NULL) || RAND_status() != 1) {
        HTAlert("AmiSSL initialization or secure random generation failed.");
        tls_cleanup();
        return 0;
    }
    atexit(tls_cleanup);
    return 1;
}

/* Return 1 when ready, HT_INTERRUPTED for user cancel, -1 for error/timeout. */
static int tls_wait(ALynxTLS *connection, int error)
{
    int tries;
    if (error != SSL_ERROR_WANT_READ && error != SSL_ERROR_WANT_WRITE)
        return -1;
    if (connection->fd < 0 || connection->fd >= FD_SETSIZE)
        return -1;
    for (tries = 0; tries < 600; ++tries) {
        fd_set fds;
        struct timeval timeout;
        int rc;
        if (HTCheckForInterrupt()) return HT_INTERRUPTED;
        FD_ZERO(&fds);
        FD_SET(connection->fd, &fds);
        timeout.tv_sec = 0;
        timeout.tv_usec = 100000;
        rc = WaitSelect(connection->fd + 1,
                        error == SSL_ERROR_WANT_READ ? &fds : NULL,
                        error == SSL_ERROR_WANT_WRITE ? &fds : NULL,
                        NULL, &timeout, NULL);
        if (rc > 0) return 1;
        if (rc < 0) return -1;
    }
    return -1;
}

void alynx_tls_close(ALynxTLS *connection)
{
    if (!connection) return;
    if (connection->ssl) {
        if (connection->connected) (void)SSL_shutdown(connection->ssl);
        SSL_free(connection->ssl);
    }
    if (connection->context) SSL_CTX_free(connection->context);
    free(connection);
}

ALynxTLS *alynx_tls_connect(int fd, const char *host)
{
    ALynxTLS *connection;
    const char *cafile;
    struct in_addr ipv4;
    int val = 1, rc, error, wait;
    if (!tls_init()) return NULL;
    connection = calloc(1, sizeof(*connection));
    if (!connection) return NULL;
    connection->fd = fd;
    connection->context = SSL_CTX_new(TLS_client_method());
    if (!connection->context) goto failed;
    if (!SSL_CTX_set_min_proto_version(connection->context, TLS1_2_VERSION))
        goto failed;
    SSL_CTX_set_verify(connection->context, SSL_VERIFY_PEER, NULL);
    cafile = getenv("ALYNX_CA_FILE");
    /* An explicit CA file replaces the system roots for reproducible tests. */
    if (cafile && *cafile) {
        if (SSL_CTX_load_verify_locations(connection->context, cafile, NULL) != 1)
            goto failed;
    } else if (SSL_CTX_set_default_verify_paths(connection->context) != 1)
        goto failed;
    connection->ssl = SSL_new(connection->context);
    if (!connection->ssl) goto failed;
    /* Address literals need an IP SAN, not a DNS hostname check. */
#undef inet_aton
    if (inet_aton(host, &ipv4)) {
        if (!X509_VERIFY_PARAM_set1_ip_asc(SSL_get0_param(connection->ssl), host))
            goto failed;
    } else {
        X509_VERIFY_PARAM_set_hostflags(SSL_get0_param(connection->ssl),
                                         X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
        if (!SSL_set_tlsext_host_name(connection->ssl, host) ||
            !X509_VERIFY_PARAM_set1_host(SSL_get0_param(connection->ssl), host, 0))
            goto failed;
    }
    if (SSL_set_fd(connection->ssl, fd) != 1) goto failed;
    if (IoctlSocket(fd, FIONBIO, &val) < 0) goto failed;
    for (;;) {
        if (HTCheckForInterrupt()) goto failed;
        ERR_clear_error();
        rc = SSL_connect(connection->ssl);
        if (rc == 1) break;
        error = SSL_get_error(connection->ssl, rc);
        wait = tls_wait(connection, error);
        if (wait != 1) goto failed;
    }
    if (SSL_get_verify_result(connection->ssl) != X509_V_OK ||
        !SSL_get0_peer_certificate(connection->ssl))
        goto failed;
    connection->connected = 1;
    if (TRACE) fprintf(stderr, "AmiSSL: verified TLS connection (%s)\n",
                       SSL_get_version(connection->ssl));
    return connection;

failed:
    if (connection->ssl) {
        long verify = SSL_get_verify_result(connection->ssl);
        if (verify != X509_V_OK)
            fprintf(stderr, "AmiSSL: certificate verification failed: %s\n",
                    X509_verify_cert_error_string(verify));
    }
    if (TRACE) {
        unsigned long code;
        while ((code = ERR_get_error()) != 0)
            fprintf(stderr, "AmiSSL: %s\n", ERR_error_string(code, NULL));
    }
    HTAlert("HTTPS connection failed (TLS or certificate verification).");
    alynx_tls_close(connection);
    return NULL;
}

int alynx_tls_read(void *transport, void *buffer, unsigned size)
{
    ALynxTLS *connection = (ALynxTLS *)transport;
    for (;;) {
        int rc, error, wait;
        if (HTCheckForInterrupt()) return HT_INTERRUPTED;
        ERR_clear_error();
        rc = SSL_read(connection->ssl, buffer, (int)size);
        if (rc > 0) return rc;
        error = SSL_get_error(connection->ssl, rc);
        if (error == SSL_ERROR_ZERO_RETURN) return 0;
        wait = tls_wait(connection, error);
        if (wait != 1) {
            if (wait == HT_INTERRUPTED) return HT_INTERRUPTED;
            if (TRACE) fprintf(stderr, "AmiSSL: TLS read error %d\n", error);
            return -1; /* Do not accept an unauthenticated EOF as completion. */
        }
    }
}

int alynx_tls_write(ALynxTLS *connection, const void *buffer, unsigned size)
{
    unsigned sent = 0;
    const char *data = (const char *)buffer;
    while (sent < size) {
        int rc, error, wait;
        if (HTCheckForInterrupt()) return HT_INTERRUPTED;
        ERR_clear_error();
        rc = SSL_write(connection->ssl, data + sent, (int)(size - sent));
        if (rc > 0) {
            sent += rc;
            continue;
        }
        error = SSL_get_error(connection->ssl, rc);
        wait = tls_wait(connection, error);
        if (wait != 1) return wait;
    }
    return (int)sent;
}
