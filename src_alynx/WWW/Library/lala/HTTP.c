/*	HyperText Tranfer Protocol	- Client implementation		HTTP.c
**	==========================
** Modified:
** 27 Jan 1994  PDM  Added Ari Luotonen's Fix for Reload when using proxy
**                   servers.
*/

#include "HTUtils.h"
#include "tcp.h"

#include "HTTP.h"

#define HTTP_VERSION	"HTTP/1.1"

#define HTTP_PORT   80
#define HTTPS_PORT  443
#define SNEWS_PORT  563

#ifdef ALYNX_AMISSL
#include "tls.h"
#define HTTP_NETREAD(s,b,n) (tls ? alynx_tls_read(tls,b,n) : NETREAD(s,b,n))
#define HTTP_NETWRITE(s,b,n) (tls ? alynx_tls_write(tls,b,n) : NETWRITE(s,b,n))
#define HTTP_CLOSE(s) do { if (tls) { alynx_tls_close(tls); tls = NULL; } \
                          if ((s) >= 0) { NETCLOSE(s); (s) = -1; } } while (0)
#else
#define HTTP_NETREAD   NETREAD
#define HTTP_NETWRITE  NETWRITE
#define HTTP_CLOSE(s) do { if ((s) >= 0) { NETCLOSE(s); (s) = -1; } } while (0)
#endif


#include "HTParse.h"
#include "HTTCP.h"
#include "HTFormat.h"
#include "HTFile.h"
#include <ctype.h>
#include "HTAlert.h"
#include "HTMIME.h"
#include "HTChunk.h"
#include <limits.h>
#include "HTML.h"
#include "HTInit.h"
#include "HTAABrow.h"

#include "LYLeaks.h"

#ifdef NO_BCOPY
#define bcopy(s, d, n) memcpy((d), (s), (n))
#endif /* NO_BCOPY */

/* #define TRACE 1 */

struct _HTStream 
{
  HTStreamClass * isa;
};

extern char * HTAppName;	/* Application name: please supply */
extern char * HTAppVersion;	/* Application version: please supply */
extern char * personal_mail_address;	/* User's name/email address */

extern BOOLEAN using_proxy;    /* are we using an HTTP gateway? */
PUBLIC BOOLEAN reloading = FALSE;	/* Reloading => send no-cache pragma to proxy */

extern char LYUserSpecifiedURL; /* Is the URL a goto? */

extern BOOLEAN keep_mime_headers;   /* Include mime headers and force source dump */
extern BOOLEAN no_url_redirection;  /* Don't follow Location: URL for */
extern char *redirecting_url;
extern char *http_error_file;    /* Store HTTP status code in this file */

PUBLIC BOOLEAN HTUseRawLatin = FALSE;

/* Preserve the authority in Host for direct requests.
 * Keep the original authority (including an explicit port), but never
 * copy userinfo, control characters or malformed ports into a header.
 * The native transport supports IPv4 and DNS names, not IPv6 literals. */
static char *http_request_authority(CONST char *url)
{
    char *host = HTParse(url, "", PARSE_HOST);
    char *p;
    unsigned long port = 0;
    int digits = 0;
    if (!host || !*host || strlen(host) > 259) goto invalid;
    p = host;
    while (*p && *p != ':') {
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
              (*p >= '0' && *p <= '9') || *p == '.' || *p == '-' ||
              *p == '_')) goto invalid;
        ++p;
    }
    if (p == host || p - host > 253) goto invalid;
    if (*p == ':') {
        ++p;
        while (*p >= '0' && *p <= '9') {
            if (++digits > 5) goto invalid;
            port = 10 * port + (*p++ - '0');
        }
        if (*p || !digits || !port || port > 65535) goto invalid;
    }
    return host;

invalid:
    FREE(host);
    return NULL;
}

/* Framing is shared by the plain and AmiSSL transports. Keep one read-ahead
 * buffer so the MIME converter only sees headers and decoded entity bytes. */
struct HTTPResponse {
    int socket;
#ifdef ALYNX_AMISSL
    ALynxTLS *tls;
#endif
    char buf[4096];
    int pos, end;
    unsigned long remaining;
    int chunked, has_length, chunk_end, finished;
};

static int http_fill(struct HTTPResponse *r)
{
    int socket = r->socket;
#ifdef ALYNX_AMISSL
    ALynxTLS *tls = r->tls;
#endif
    r->pos = r->end = 0;
    r->end = HTTP_NETREAD(socket, r->buf, sizeof(r->buf));
    return r->end;
}

static int http_read_line(struct HTTPResponse *r, char *line, int capacity)
{
    int n = 0;

    while (n < capacity - 1) {
        int status;
        char c;
        if (r->pos == r->end && (status = http_fill(r)) <= 0) {
            if (status < 0 || !n)
                return status;
            break;
        }
        c = r->buf[r->pos++];
        line[n++] = c;
        if (c == LF)
            break;
    }
    line[n] = '\0';
    return n;
}

static int http_number(const char *p, const char **end, unsigned base,
                       unsigned long *value)
{
    const char *start = p;
    unsigned long result = 0;

    for (; *p; ++p) {
        unsigned digit;
        if (*p >= '0' && *p <= '9')
            digit = *p - '0';
        else if (*p >= 'a' && *p <= 'f')
            digit = *p - 'a' + 10;
        else if (*p >= 'A' && *p <= 'F')
            digit = *p - 'A' + 10;
        else
            break;
        if (digit >= base)
            break;
        if (result > (ULONG_MAX - digit) / base)
            return 0;
        result = result * base + digit;
    }
    *end = p;
    *value = result;
    return p != start;
}

static const char *http_skip_space(const char *p)
{
    while (*p == ' ' || *p == '\t')
        ++p;
    return p;
}

static int http_status(const char *line)
{
    if ((strncmp(line, "HTTP/1.1 ", 9) && strncmp(line, "HTTP/1.0 ", 9)) ||
        line[9] < '1' || line[9] > '5' ||
        line[10] < '0' || line[10] > '9' ||
        line[11] < '0' || line[11] > '9' ||
        (line[12] != ' ' && line[12] != CR && line[12] != LF))
        return 0;
    return (line[9] - '0') * 100 + (line[10] - '0') * 10 + line[11] - '0';
}

static int http_read_headers(struct HTTPResponse *r, HTChunk *headers,
                             char **location, char *line, int capacity)
{
    int n, framing_field = 0;

    while ((n = http_read_line(r, line, capacity)) > 0) {
        char *value, *end;
        int line_end = n - 1;

        if (line[line_end] != LF || memchr(line, '\0', n) ||
            headers->size + n > 65536)
            return -1;
        HTChunkPuts(headers, line);
        if (line_end > 0 && line[line_end - 1] == CR)
            --line_end;
        line[line_end] = '\0';
        if (!line_end)
            return 1;
        if (line[0] == ' ' || line[0] == '\t') {
            if (framing_field)
                return -1;
            continue;
        }
        framing_field = 0;
        value = strchr(line, ':');
        if (!value)
            continue;
        *value++ = '\0';
        value = (char *)http_skip_space(value);
        end = value + strlen(value);
        while (end > value && (end[-1] == ' ' || end[-1] == '\t'))
            *--end = '\0';

        if (!strcasecomp(line, "Content-Length")) {
            const char *tail;
            unsigned long size;
            if (!http_number(value, &tail, 10, &size) || *tail ||
                (r->has_length && r->remaining != size))
                return -1;
            r->remaining = size;
            r->has_length = framing_field = 1;
        } else if (!strcasecomp(line, "Transfer-Encoding")) {
            if (r->chunked || strcasecomp(value, "chunked"))
                return -1;
            r->chunked = framing_field = 1;
        } else if (!strcasecomp(line, "Location") && *value && !*location) {
            StrAllocCopy(*location, value);
        }
    }
    return n == HT_INTERRUPTED ? n : -1;
}

static int http_next_chunk(struct HTTPResponse *r)
{
    char line[1024];
    const char *tail;
    int n, total = 0;

    if (r->chunk_end) {
        n = http_read_line(r, line, 4);
        if (n != 2 || line[0] != CR || line[1] != LF)
            return n == HT_INTERRUPTED ? n : -1;
    }
    n = http_read_line(r, line, sizeof(line));
    if (n < 3 || line[n - 2] != CR || line[n - 1] != LF ||
        memchr(line, '\0', n))
        return n == HT_INTERRUPTED ? n : -1;
    line[n - 2] = '\0';
    if (!http_number(line, &tail, 16, &r->remaining))
        return -1;
    tail = http_skip_space(tail);
    if (*tail && *tail != ';')
        return -1;
    r->chunk_end = 1;
    if (r->remaining)
        return 1;

    /* After the last chunk there may be trailer fields. They are not MIME
     * headers and cannot change the interpretation of the received entity. */
    while ((n = http_read_line(r, line, sizeof(line))) > 0) {
        total += n;
        if (n < 2 || line[n - 2] != CR || line[n - 1] != LF || total > 65536)
            return -1;
        if (n == 2) {
            r->finished = 1;
            return 0;
        }
    }
    return n == HT_INTERRUPTED ? n : -1;
}

static int http_read_body(void *transport, void *buffer, unsigned size)
{
    struct HTTPResponse *r = transport;
    int n, framed = r->chunked || r->has_length;

    if (r->finished)
        return 0;
    if (r->chunked && !r->remaining) {
        n = http_next_chunk(r);
        if (n <= 0)
            return n;
    }
    if (framed && !r->remaining)
        return 0;
    if (r->pos == r->end && (n = http_fill(r)) <= 0)
        return !n && framed ? -1 : n;
    n = r->end - r->pos;
    if (size < (unsigned)n)
        n = size;
    if (framed && r->remaining < (unsigned)n)
        n = r->remaining;
    memcpy(buffer, r->buf + r->pos, n);
    r->pos += n;
    if (framed)
        r->remaining -= n;
    return n;
}

/*		Load Document from HTTP Server			HTLoadHTTP()
**		==============================
**
**	Given a hypertext address, this routine loads a document.
**
**
** On entry,
**	arg	is the hypertext reference of the article to be loaded.
**
** On exit,
**	returns	>=0	If no error, a good socket number
**		<0	Error.
**
**	The socket must be closed by the caller after the document has been
**	read.
**
*/
PUBLIC int HTLoadHTTP ARGS4 (
	CONST char *, 		arg,
	HTParentAnchor *,	anAnchor,
	HTFormat,		format_out,
	HTStream*,		sink)
{
  int s = -1;             /* Socket number for returned data */
  int secure = 0;
#ifdef ALYNX_AMISSL
  ALynxTLS *tls = NULL;
  char *authority = NULL;
  char *tls_host = NULL;
#endif
  char *url = (char *)arg;	/* The URL which get_physical() returned */
  char *http_authority = NULL; /* Host header for direct plain HTTP */
  char *command;		/* The whole command */
  struct HTTPResponse response;
  HTChunk *headers;
  char *location;
  char response_line[8192];
  const char *initial;
  int initial_length;
  int in_response, interim_count;
  int status;
  char crlf[3];
  HTStream *target;		/* Unconverted data */
  HTFormat format_in;		/* Format arriving in the message */
  int do_head = 0;		/* Whether or not we should do a head */
  int do_post = 0;		/* ARE WE posting ? */
  char *METHOD;

  BOOLEAN extensions;
  char line[256];
  int rv;
  int already_retrying = 0;

  HTUseRawLatin = FALSE;

  if(anAnchor->isHEAD)
      do_head = TRUE;
  else if(anAnchor->post_data)
      do_post = TRUE;

  if (!url)
    {
      status = -3;
      _HTProgress ("Bad request.");
      goto done;
    }
  if (!*url) 
    {
      status = -2;
      _HTProgress ("Bad request.");
      goto done;
    }

  secure = !strncasecomp(url, "https:", 6);
#ifdef ALYNX_AMISSL
  if (secure) {
      char *p, *colon;
      unsigned long port;
      authority = HTParse(url, "", PARSE_HOST);
      if (using_proxy) {
          HTAlert("This HTTPS build supports direct connections only.");
          status = HT_NO_DATA;
          goto done;
      }
      if (!authority || !*authority || strlen(authority) > 259) {
          HTAlert("Invalid HTTPS server name.");
          status = HT_NO_DATA;
          goto done;
      }
      for (p = authority; *p; ++p) {
          if (!(isalnum((unsigned char)*p) || *p == '.' ||
                *p == '-' || *p == ':')) {
              HTAlert("Invalid HTTPS server name.");
              status = HT_NO_DATA;
              goto done;
          }
      }
      StrAllocCopy(tls_host, authority);
      colon = strchr(tls_host, ':');
      if (colon) {
          *colon++ = 0;
          p = colon;
          while (*p && isdigit((unsigned char)*p)) ++p;
          port = strtoul(colon, NULL, 10);
          if (!*colon || *p || strlen(colon) > 5 || !port || port > 65535) {
              HTAlert("Invalid HTTPS port.");
              status = HT_NO_DATA;
              goto done;
          }
      }
      if (!*tls_host || strlen(tls_host) > 253) {
          status = HT_NO_DATA;
          goto done;
      }
  }
#endif

  if (!secure && !using_proxy) {
      http_authority = http_request_authority(url);
      if (!http_authority) {
          HTAlert("Invalid HTTP server name or port.");
          status = HT_NO_DATA;
          goto done;
      }
  }

  sprintf(crlf, "%c%c", CR, LF);

  extensions = YES;

 try_again:
  memset(&response, 0, sizeof(response));
  headers = NULL;
  location = NULL;
  in_response = interim_count = 0;

#ifndef ALYNX_AMISSL
  if (secure) {
      HTAlert("This client does not contain support for HTTPS URLs.");
      status = HT_NO_DATA;
      goto done;
  }
#endif
  status = HTDoConnect(arg, secure ? "HTTPS" : "HTTP",
                       secure ? HTTPS_PORT : HTTP_PORT, &s);
  if (status == HT_INTERRUPTED)
    {
      /* Interrupt cleanly. */
      if (TRACE)
        fprintf (stderr,
                 "HTTP: Interrupted on connect; recovering cleanly.\n");
      _HTProgress ("Connection interrupted.");
      /* status already == HT_INTERRUPTED */
      goto done;
    }
  if (status < 0) 
    {
      if (TRACE) 
        fprintf(stderr, 
            "HTTP: Unable to connect to remote host for `%s' (errno = %d).\n",
	    url, SOCKET_ERRNO);
      HTAlert("Unable to connect to remote host.");
      status = HT_NO_DATA;
      goto done;
    }

#ifdef ALYNX_AMISSL
  if (secure) {
      tls = alynx_tls_connect(s, tls_host);
      if (!tls) {
          status = HT_NO_DATA;
          goto done;
      }
  }
#endif
  /*	Ask that node for the document,
  **	omitting the host name & anchor
  */
  {
    char * p1 = (HTParse(url, "", PARSE_PATH|PARSE_PUNCTUATION));
    command = malloc(5 + strlen(p1)+ 2 + 31 + 
		/* Referer: field */
		((LYUserSpecifiedURL || !HTLoadedDocumentURL()) ? 0 :
                                (strlen(HTLoadedDocumentURL()) + 10)));

    if (do_post) {
      METHOD = "POST";
      strcpy(command, "POST ");
    } else if(do_head) {
      METHOD = "HEAD";
      strcpy(command, "HEAD ");
    } else {
      METHOD = "GET";
      strcpy(command, "GET ");
    }

    /* if we are using a proxy gateway don't copy in the first slash
     * of say: /gopher://a;lkdjfl;ajdf;lkj/;aldk/adflj
     * so that just gopher://.... is sent.
     */
    if (using_proxy)
        strcat(command, p1+1);
    else
        strcat(command, *p1 ? p1 : "/");
    free(p1);
  }
  if (extensions) 
    {
      strcat(command, " ");
      strcat(command, using_proxy ? "HTTP/1.0" : HTTP_VERSION);
    }

  strcat(command, crlf);	/* CR LF, as in rfc 977 */

  if (extensions) 
    {
      int n, i;
      extern char * language; /* Lynx's preferred language - FM */
      extern char * pref_charset; /* Lynx's preferred character set - MM */

#ifdef ALYNX_AMISSL
      if (secure) {
          StrAllocCat(command, "Host: ");
          StrAllocCat(command, authority);
          StrAllocCat(command, crlf);
      }
#endif
      if (http_authority) {
          StrAllocCat(command, "Host: ");
          StrAllocCat(command, http_authority);
          StrAllocCat(command, crlf);
      }
      StrAllocCat(command, "Connection: close");
      StrAllocCat(command, crlf);
      StrAllocCat(command, "Accept-Encoding: identity");
      StrAllocCat(command, crlf);
      if (!HTPresentations) HTFormatInit();
      n = HTList_count(HTPresentations);

      for(i=0; i<n; i++) 
        {
          HTPresentation * pres = HTList_objectAt(HTPresentations, i);
          if (pres->rep_out == WWW_PRESENT)
            {
	      if(pres->rep == WWW_SOURCE) 
		  sprintf(line, "Accept: */*%c%c", CR, LF);
  	      else
                  sprintf(line, "Accept: %s%c%c", 
					HTAtom_name(pres->rep), CR, LF);
              StrAllocCat(command, line);
            }
        }

      if (language) {
	  sprintf(line, "Accept-Language: %s; q=1%c%c", language, CR, LF);
	  StrAllocCat(command, line);
	  sprintf(line, "Accept-Language: *; q=0.1%c%c", CR, LF);
	  StrAllocCat(command, line);
      }

      if (pref_charset && *pref_charset) {
	  sprintf(line, "Accept-Charset: %s; q=1%c%c", pref_charset, CR, LF);
	  StrAllocCat(command, line);
	  sprintf(line, "Accept-Charset: *; q=0.1%c%c", CR, LF);
	  StrAllocCat(command, line);
      }

      /*
       * When reloading give no-cache pragma to proxy server to make
       * it refresh its cache. -- Ari L. <luotonen@dxcern.cern.ch>
       *
       * Also send it as a Cache-Control header for HTTP/1.1. - FM
       */
      if (reloading) {
          sprintf(line, "Pragma: no-cache%c%c", CR, LF);
          StrAllocCat(command, line);
          sprintf(line, "Cache-Control: no-cache%c%c", CR, LF);
          StrAllocCat(command, line);
      }
      reloading = FALSE;           /* Now turn it off again if on */

      sprintf(line, "User-Agent:  %s/%s  libwww/%s%c%c",
              HTAppName ? HTAppName : "unknown",
              HTAppVersion ? HTAppVersion : "0.0",
              HTLibraryVersion, CR, LF);
      StrAllocCat(command, line);

      if(!secure && personal_mail_address) {
          sprintf(line, "From:  %s%c%c", personal_mail_address, CR,LF);
          StrAllocCat(command, line);
      }

      if(!secure && !LYUserSpecifiedURL && HTLoadedDocumentURL() &&
         strncasecomp(HTLoadedDocumentURL(), "https:", 6)) {
          StrAllocCat(command, "Referer:  ");
          StrAllocCat(command, (char *)HTLoadedDocumentURL());
          sprintf(line, "%c%c", CR, LF);
          StrAllocCat(command, line);
      }

      if (!secure) {
        char *docname;
        char *hostname;
        char *colon;
        int portnumber;
        char *auth;

        docname = HTParse(url, "", PARSE_PATH);
        hostname = HTParse(url, "", PARSE_HOST);
        if (hostname &&
            NULL != (colon = strchr(hostname, ':'))) 
          {
            *(colon++) = '\0';	/* Chop off port number */
            portnumber = atoi(colon);
          }
        else if(!strncmp(url, "https", 5))
	  {
	    portnumber = HTTPS_PORT;
	  }
        else 
	  {
	    portnumber = HTTP_PORT;
	  }

        if (NULL!=(auth=HTAA_composeAuth(hostname, portnumber, docname))) 
          {
            sprintf(line, "%s%c%c", auth, CR, LF);
            StrAllocCat(command, line);
          }
        if (TRACE) 
          {
            if (auth)
              fprintf(stderr, "HTTP: Sending authorization: %s\n", auth);
            else
              fprintf(stderr, "HTTP: Not sending authorization (yet)\n");
          }
        FREE(hostname);
        FREE(docname);
      }
    }

  if (do_post)
    {
      const char *content_type = anAnchor->post_content_type;
      if (!content_type || !*content_type)
          content_type = "application/x-www-form-urlencoded";
      StrAllocCat(command, "Content-Type: ");
      StrAllocCat(command, content_type);
      StrAllocCat(command, crlf);
      sprintf(line, "Content-Length: %lu%s",
              (unsigned long)strlen(anAnchor->post_data), crlf);
      StrAllocCat(command, line);
    }

  StrAllocCat(command, crlf);  /* End of headers. */

  if (TRACE)
    fprintf (stderr, "Writing headers:\n%s----------------------------------\n",
             command);

  /* Send exactly Content-Length bytes after the header separator. */
  if (do_post)
      StrAllocCat(command, anAnchor->post_data);

  _HTProgress ("Sending HTTP request.");

  {
      unsigned sent = 0, size = strlen(command);
      while (sent < size) {
          status = HTTP_NETWRITE(s, command + sent, size - sent);
          if (status <= 0)
              break;
          sent += status;
      }
      free(command);
      if (sent != size) {
          if (status == HT_INTERRUPTED) {
              _HTProgress("Connection interrupted.");
              goto done;
          }
          if (!secure && !already_retrying && !do_post && !do_head &&
              (SOCKET_ERRNO == ENOTCONN || SOCKET_ERRNO == ECONNRESET ||
               SOCKET_ERRNO == EPIPE)) {
              HTTP_CLOSE(s);
              extensions = NO;
              already_retrying = 1;
              _HTProgress("Retrying as HTTP0 request.");
              goto try_again;
          }
          HTAlert("Unexpected network write error; connection aborted.");
          status = HT_NO_DATA;
          goto done;
      }
  }

  if (TRACE)
    fprintf (stderr, "HTTP: WRITE delivered OK\n");
  _HTProgress ("HTTP request sent; waiting for response.");

  status = HT_NO_DATA;
  response.socket = s;
#ifdef ALYNX_AMISSL
  response.tls = tls;
#endif

  for (;;) {
    int code = 0, interim = 0;
    int n = http_read_line(&response, response_line, sizeof(response_line));

    if (n <= 0) {
        if (n == HT_INTERRUPTED) {
            status = n;
            goto clean_up;
        }
        if (!secure && !already_retrying && !do_post && !do_head &&
            !in_response && (n == 0 || SOCKET_ERRNO == ENOTCONN ||
             SOCKET_ERRNO == ECONNRESET || SOCKET_ERRNO == EPIPE)) {
            HTTP_CLOSE(s);
            extensions = NO;
            already_retrying = 1;
            _HTProgress("Retrying as HTTP0 request.");
            goto try_again;
        }
        goto bad_response;
    }

    if (TRACE)
        fprintf(stderr, "HTTP: Rx: %s", response_line);
    code = http_status(response_line);
    if (!code) {
        HTAtom *encoding;
        if (secure || in_response || !strncasecomp(response_line, "HTTP/", 5))
            goto bad_response;

        if (extensions && !do_post && !do_head &&
            (!strncmp(response_line, "<TITLE>Bad File Request</TITLE>", 31) ||
             !strncmp(response_line, "Address should begin with", 25) ||
             !strncmp(response_line, "<TITLE>Help ", 12) ||
             !strncmp(response_line, "Document address invalid or access not authorised", 50))) {
            HTTP_CLOSE(s);
            extensions = NO;
            already_retrying = 1;
            _HTProgress("Retrying as HTTP0 request.");
            goto try_again;
        }
        format_in = HTFileFormat(url, &encoding);
        if (!strncmp(HTAtom_name(format_in), "text/plain", 10))
            format_in = WWW_HTML;
        initial = response_line;
        initial_length = n;
        break;
    }

    in_response = 1;
    if (response_line[n - 1] != LF || memchr(response_line, '\0', n))
        goto bad_response;
    interim = code < 200;
    if (code == 101 || (interim && ++interim_count > 8))
        goto bad_response;

    headers = HTChunkCreate(1024);
    HTChunkPuts(headers, response_line);
    n = http_read_headers(&response, headers, &location,
                          response_line, sizeof(response_line));
    if (n == HT_INTERRUPTED) {
        status = n;
        goto clean_up;
    }
    if (n < 0 || (response.chunked && response.has_length))
        goto bad_response;
    HTChunkTerminate(headers);
    if (interim) {
        HTChunkFree(headers);
        headers = NULL;
        FREE(location);
        response.chunked = response.has_length = 0;
        response.remaining = 0;
        continue;
    }

    if (http_error_file) {
        FILE *file;
#ifdef SERVER_STATUS_ONLY
        file = fopen(http_error_file, "w");
        if (file) fprintf(file, "error=%d\n", code);
#else
        file = fopen(http_error_file, "a");
        if (file) {
            char *end = strchr(headers->data, LF);
            fprintf(file, "   URL=%s (%s)\nSTATUS=%.*s\n", url, METHOD,
                    (int)(end - headers->data), headers->data);
        }
#endif
        if (file) fclose(file);
    }

    initial = strchr(headers->data, LF) + 1;
    initial_length = strlen(initial);
    if (code == 401 && !secure) {
        char *auth_headers = NULL;
        int retry;
        extern BOOLEAN dump_output_immediately;
        extern char *authentication_info[2];

        StrAllocCopy(auth_headers, initial);
        retry = HTAA_shouldRetryWithAuth(auth_headers, initial_length, -1);
        FREE(auth_headers);
        if (retry) {
            if (dump_output_immediately && !authentication_info[0]) {
                fprintf(stderr, "HTTP: Access authorization required.\n"
                                "Use the -auth=id:pw parameter.\n");
                goto clean_up;
            }
            HTTP_CLOSE(s);
            HTChunkFree(headers);
            FREE(location);
            _HTProgress("Retrying with access authorization information.");
            goto try_again;
        }
    }

    if (code >= 300 && code < 400 && code != 304 &&
        !no_url_redirection && !do_head && !keep_mime_headers) {
        if (secure && do_post && (code == 307 || code == 308)) {
            HTAlert("HTTPS POST redirect requiring resubmission refused.");
            goto clean_up;
        }
        if (!location)
            goto bad_response;
        if (secure) {
            char *absolute = HTParse(location, url, PARSE_ALL);
            if (!absolute || strncasecomp(absolute, "https://", 8)) {
                FREE(absolute);
                HTAlert("HTTPS redirect to a non-HTTPS URL refused.");
                goto clean_up;
            }
            StrAllocCopy(redirecting_url, absolute);
            FREE(absolute);
        } else {
            StrAllocCopy(redirecting_url, location);
        }
        status = HT_REDIRECTING;
        goto clean_up;
    }

    if (!do_head && !keep_mime_headers && (code == 204 || code == 304))
        goto clean_up;
    response.finished = do_head || code == 204 || code == 304;
    format_in = HTAtom_for("www/mime");
    if (do_head || keep_mime_headers) {
        initial = headers->data;
        initial_length = strlen(initial);
        format_in = HTAtom_for("text/plain");
    }
    break;
  }

  target = HTStreamStack(format_in, format_out, sink, anAnchor);
  if (!target) {
      _HTProgress("No known way of converting this response.");
      goto clean_up;
  }
  (*target->isa->put_block)(target, initial, initial_length);
  if (anAnchor->charset &&
      (!strcasecomp(anAnchor->charset, "iso-8859-2") ||
       !strcasecomp(anAnchor->charset, "koi8-r")))
      HTUseRawLatin = TRUE;

  rv = HTCopyWithReader(s, &response, target, http_read_body);
  if (rv == HT_LOADED) {
      (*target->isa->_free)(target);
      status = HT_LOADED;
  } else if (rv == HT_INTERRUPTED || rv == -1) {
      status = HT_INTERRUPTED;
  } else {
      HTAlert("Incomplete or invalid HTTP response.");
  }
  goto clean_up;

bad_response:
  HTAlert("Incomplete or invalid HTTP response.");

clean_up:
  HTUseRawLatin = FALSE;
  if (headers)
      HTChunkFree(headers);
  FREE(location);

done:
  FREE(http_authority);
  HTTP_CLOSE(s);
#ifdef ALYNX_AMISSL
  FREE(authority);
  FREE(tls_host);
#endif
  /* Clear out on exit, just in case. */
  do_head = 0;
  do_post = 0;
  return status;
}


/*	Protocol descriptor
*/

#ifdef GLOBALDEF_IS_MACRO
#define _HTTP_C_GLOBALDEF_1_INIT { "http", HTLoadHTTP, 0}
GLOBALDEF (HTProtocol,HTTP,_HTTP_C_GLOBALDEF_1_INIT);
#define _HTTP_C_GLOBALDEF_2_INIT { "https", HTLoadHTTP, 0}
GLOBALDEF (HTProtocol,HTTPS,_HTTP_C_GLOBALDEF_2_INIT);
#else
GLOBALDEF PUBLIC HTProtocol HTTP = { "http", HTLoadHTTP, 0 };
GLOBALDEF PUBLIC HTProtocol HTTPS = { "https", HTLoadHTTP, 0 };
#endif /* GLOBALDEF_IS_MACRO */
