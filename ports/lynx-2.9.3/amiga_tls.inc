/* AmiSSL adapter for the clib2 build. HTTP.c still owns the file descriptor. */
#undef BOOL
#include <utility/tagitem.h>
#include <native_network.h>
#include <proto/exec.h>
#include <proto/amisslmaster.h>
#include <libraries/amisslmaster.h>
#include <sys/clib2_io.h>
#include <openssl/x509v3.h>
#define BOOL BOOLEAN

struct Library *AmiSSLMasterBase, *AmiSSLBase, *AmiSSLExtBase;
extern struct Library *__SocketBase;

static SSL_CTX *context;
static BOOL amissl_open;

static void close_amissl(void)
{
    if (context)
        SSL_CTX_free(context);
    context = NULL;
    if (amissl_open)
        CloseAmiSSL();
    amissl_open = FALSE;
    AmiSSLBase = AmiSSLExtBase = NULL;
    if (AmiSSLMasterBase)
        CloseLibrary(AmiSSLMasterBase);
    AmiSSLMasterBase = NULL;
}

static BOOL init_amissl(void)
{
    const char *ca_file;
    struct TagItem tags[] = {
        { AmiSSL_UsesOpenSSLStructs, FALSE },
        { AmiSSL_GetAmiSSLBase, (ULONG)&AmiSSLBase },
        { AmiSSL_GetAmiSSLExtBase, (ULONG)&AmiSSLExtBase },
        { AmiSSL_SocketBase, (ULONG)__SocketBase },
        { AmiSSL_ErrNoPtr, (ULONG)&errno },
        { TAG_DONE, 0 }
    };

    if (!NativeHasTLSCPU()) {
        HTAlert(NATIVE_HTTPS_CPU_ERROR);
        return FALSE;
    }
    if (context)
        return TRUE;
    if (!__SocketBase) {
        HTAlert("HTTPS requires bsdsocket.library.");
        return FALSE;
    }
    AmiSSLMasterBase = OpenLibrary("amisslmaster.library", AMISSLMASTER_MIN_VERSION);
    if (!AmiSSLMasterBase) {
        HTAlert("HTTPS requires AmiSSL. amisslmaster.library could not be opened.");
        return FALSE;
    }
    if (OpenAmiSSLTagList(AMISSL_CURRENT_VERSION, tags) != 0)
        goto failed;
    amissl_open = TRUE;
    if (OPENSSL_init_ssl(0, NULL) != 1 || RAND_status() != 1)
        goto failed;

    context = SSL_CTX_new(TLS_client_method());
    if (!context || SSL_CTX_set_min_proto_version(context, TLS1_2_VERSION) != 1)
        goto failed;
    SSL_CTX_set_verify(context, SSL_VERIFY_PEER, NULL);
    SSL_CTX_set_mode(context, SSL_MODE_AUTO_RETRY);
    ca_file = LYGetEnv("ALYNX_CA_FILE");
    if (ca_file && *ca_file) {
        if (SSL_CTX_load_verify_locations(context, ca_file, NULL) != 1)
            goto failed;
    } else if (SSL_CTX_set_default_verify_paths(context) != 1) {
        goto failed;
    }
    if (atexit(close_amissl) != 0)
        goto failed;
    return TRUE;

failed:
    close_amissl();
    HTAlert("AmiSSL initialization or setup of trust roots failed.");
    return FALSE;
}

SSL *HTSSLConnect(int fd, const char *url, int min_version, int max_version)
{
    struct _fd *descriptor = __get_fd(fd);
    char *authority, *host, *port;
    int port_number;
    struct in_addr ipv4;
    SSL *connection;
    long verify;
    unsigned long error;

    if (!descriptor || !(descriptor->fd_Flags & FDF_IS_SOCKET))
        return NULL;
    if ((max_version && max_version < TLS1_2_VERSION) || !init_amissl())
        return NULL;
    connection = SSL_new(context);
    if (!connection)
        return NULL;

    authority = HTParse(url, "", PARSE_HOST);
    host = strchr(authority, '@');
    host = host ? host + 1 : authority;
    port = HTParsePort(host, &port_number);
    if (port)
        *port = '\0';
    if (!*host)
        goto failed;

    if (inet_aton(host, &ipv4)) {
        if (X509_VERIFY_PARAM_set1_ip_asc(SSL_get0_param(connection), host) != 1)
            goto failed;
    } else {
        X509_VERIFY_PARAM_set_hostflags(SSL_get0_param(connection),
                                         X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
        if (SSL_set_tlsext_host_name(connection, host) != 1 ||
            X509_VERIFY_PARAM_set1_host(SSL_get0_param(connection), host, 0) != 1)
            goto failed;
    }
    if (min_version > TLS1_2_VERSION &&
        SSL_set_min_proto_version(connection, min_version) != 1)
        goto failed;
    if (max_version && SSL_set_max_proto_version(connection, max_version) != 1)
        goto failed;

    /* clib2 and bsdsocket.library use different descriptor namespaces. */
    ERR_clear_error();
    if (SSL_set_fd(connection, descriptor->fd_Socket) != 1 ||
        SSL_connect(connection) != 1 ||
        SSL_get_verify_result(connection) != X509_V_OK ||
        !SSL_get0_peer_certificate(connection))
        goto failed;
    FREE(authority);
    CTRACE((tfp, "AmiSSL: verified HTTPS connection (%s)\n", SSL_get_version(connection)));
    return connection;

failed:
    verify = SSL_get_verify_result(connection);
    if (verify != X509_V_OK)
        CTRACE((tfp, "AmiSSL: certificate verification failed: %s\n",
                X509_verify_cert_error_string(verify)));
    while ((error = ERR_get_error()) != 0)
        CTRACE((tfp, "AmiSSL: %s\n", ERR_error_string(error, NULL)));
    HTAlert("HTTPS connection failed (TLS or certificate verification).");
    SSL_free(connection);
    FREE(authority);
    return NULL;
}
