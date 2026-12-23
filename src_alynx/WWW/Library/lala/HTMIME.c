/*			MIME Message Parse			HTMIME.c
**			==================
**
**	This is RFC 1341-specific code.
**	The input stream pushed into this parser is assumed to be
**	stripped on CRs, ie lines end with LF, not CR LF.
**	(It is easy to change this except for the body part where
**	conversion can be slow.)
**
** History:
**	   Feb 92	Written Tim Berners-Lee, CERN
**
*/
#include "HTUtils.h"
#include "HTMIME.h"		/* Implemented here */
#include "HTAlert.h"

#include "LYLeaks.h"


/*		MIME Object
**		-----------
*/

PUBLIC char * redirecting_url=NULL;
extern int loading_length; /* from HTFormat.c (for HTCopy) */
extern BOOLEAN dump_output_immediately;

typedef enum _MIME_state {
	MIME_TRANSPARENT,	/* put straight through to target ASAP! */
	MIME_PROBE_BODY,	/* check the first bytes before choosing a converter */
	BEGINNING_OF_LINE,
	CONTENT_,
	CONTENT_ENCODING,
	CONTENT_LENGTH,
	CONTENT_T,
	CONTENT_TRANSFER_ENCODING,
	CONTENT_TYPE,
	SKIP_GET_VALUE,		/* Skip space then get value */
	GET_VALUE,		/* Get token, or full Content-Type line */
	JUNK_LINE,		/* Ignore the rest of this folded line */
	NEWLINE,		/* Just found a LF .. maybe continuation */
	CHECK,			/* check against check_pointer */
	MIME_NET_ASCII,		/* Translate from net ascii */
	MIME_IGNORE,		/* ignore entire file */
	LOCATION		/* different URL */
	/* TRANSPARENT and IGNORE are defined as stg else in _WINDOWS */
} MIME_state;

#define VALUE_SIZE 1024		/* @@@@@@@ Arbitrary? */
#define IFF_HEADER_SIZE 12
/* AmigaDOS HUNK_HEADER, stored as a big-endian longword. */
static const unsigned char hunk_header[] = {0x00, 0x00, 0x03, 0xf3};
static const char iff_groups[][5] = {"FORM", "LIST", "CAT "};

struct _HTStream {
	CONST HTStreamClass *	isa;
	
	BOOLEAN			net_ascii;	/* Is input net ascii? */
	MIME_state		state;		/* current state */
	MIME_state		if_ok;		/* got this state if match */
	MIME_state		field;		/* remember which field */
	MIME_state		fold_state;	/* state on a fold */
	CONST char *		check_pointer;	/* checking input */
	
	char *			value_pointer;	/* storing values */
	char 			value[VALUE_SIZE];
	
	HTParentAnchor *	anchor;		/* Given on creation */
	HTStream *		sink;		/* Given on creation */
	
	char *			boundary;	/* For multipart */
	
	HTFormat		encoding;	/* Content-Transfer-Encoding */
	char *			compression_encoding;
	int			content_length;
	HTFormat		format;		/* Content-Type */
	HTStream *		target;		/* While writing out */
	HTStreamClass		targetClass;
	char			prefix[IFF_HEADER_SIZE];
	unsigned int		prefix_length;
	
	HTAtom *		targetRep;	/* Converting into? */
};


/*_________________________________________________________________________
**
**			A C T I O N 	R O U T I N E S
*/

/* Content-Type consists of a media type and optional parameters. Match
 * converters on the type alone, even for an unsupported charset. Keep
 * charset metadata for the text presentation converters. */
PRIVATE void HTMIME_content_type ARGS1(HTStream *, me)
{
    char *type = me->value;
    char *params = strchr(type, ';');
    char *end, *p;
    CONST char *charset = NULL;
    extern int current_char_set;
    extern char *LYchar_set_names[];

    if (params) *params++ = '\0';
    end = type + strlen(type);
    while (end > type && WHITE(end[-1])) *--end = '\0';
    for (p = type; *p; ++p) *p = TOLOWER(*p);
    if (*type) me->format = HTAtom_for(type);

    /* Accept whitespace and quoted values, and skip unrelated parameters. */
    p = params;
    while (p && *p) {
        char *name, *value;
        int name_len, value_len;
        while (*p && (*p == ';' || WHITE(*p))) ++p;
        if (!*p) break;
        name = p;
        while (*p && *p != '=' && *p != ';' && !WHITE(*p)) ++p;
        name_len = p - name;
        while (*p && WHITE(*p)) ++p;
        if (*p != '=') {
            while (*p && *p != ';') ++p;
            continue;
        }
        ++p;
        while (*p && WHITE(*p)) ++p;
        if (*p == '"') {
            value = ++p;
            while (*p && *p != '"') {
                if (*p == '\\' && p[1]) ++p;
                ++p;
            }
            if (!*p) break; /* Unclosed quote; ignore malformed parameter. */
            value_len = p - value;
            ++p;
        } else {
            value = p;
            while (*p && *p != ';' && !WHITE(*p)) ++p;
            value_len = p - value;
        }
        if (name_len == 7 && !strncasecomp(name, "charset", 7)) {
            if ((value_len == 8 && !strncasecomp(value, "us-ascii", 8)) ||
                (value_len == 10 && !strncasecomp(value, "iso-8859-1", 10)))
                charset = "iso-8859-1";
            else if ((value_len == 5 && !strncasecomp(value, "utf-8", 5)) ||
                     (value_len == 4 && !strncasecomp(value, "utf8", 4)))
                charset = "utf-8";
            else if (value_len == 10 && !strncasecomp(value, "iso-8859-2", 10) &&
                     !strncmp(LYchar_set_names[current_char_set], "ISO Latin 2", 11))
                charset = "iso-8859-2";
            else if (value_len == 6 && !strncasecomp(value, "koi8-r", 6) &&
                     !strncmp(LYchar_set_names[current_char_set], "KOI8-R character set", 20))
                charset = "koi8-r";
            else if (TRACE)
                fprintf(stderr, "HTMIME: unsupported charset %.*s (no conversion)\n",
                        value_len, value);
            break;
        }
        while (*p && *p != ';') ++p;
    }
    if (charset) StrAllocCopy(me->anchor->charset, charset);
}

static void HTMIME_start_body(HTStream *me)
{
    if (TRACE)
        fprintf(stderr, "HTMIME: MIME content type is %s, converting to %s\n",
                HTAtom_name(me->format), HTAtom_name(me->targetRep));
    me->target = HTStreamStack(me->format, me->targetRep, me->sink, me->anchor);
    if (!me->target)
        me->target = me->sink;
    if (me->target) {
        me->targetClass = *me->target->isa;
        me->state = MIME_TRANSPARENT;
        if (me->prefix_length)
            (*me->targetClass.put_block)(me->target, me->prefix, me->prefix_length);
    } else {
        me->state = MIME_IGNORE;
    }
}

static int iff_header_valid(const HTStream *me)
{
    const unsigned char *header = (const unsigned char *)me->prefix;
    unsigned long size = ((unsigned long)header[4] << 24) |
                         ((unsigned long)header[5] << 16) |
                         ((unsigned long)header[6] << 8) | header[7];
    unsigned int i;

    /* A group contains at least its four-byte type ID and is word-aligned. */
    if (size < 4 || size > 0x7fffffffUL || (size & 1) ||
        (me->content_length > 0 && size + 8 > (unsigned long)me->content_length))
        return 0;
    if (me->content_length <= 0) {
        /* An all-text size field is ambiguous without a response length. */
        for (i = 4; i < 8; ++i) {
            if (header[i] < ' ' || header[i] > '~')
                break;
        }
        if (i == 8)
            return 0;
    }
    for (i = 8; i < IFF_HEADER_SIZE; ++i) {
        if (header[i] < ' ' || header[i] > '~')
            return 0;
    }
    return 1;
}

/*	Character handling
**	------------------
**
**	This is a FSM parser which is tolerant as it can be of all
**	syntax errors.  It ignores field names it does not understand,
**	and resynchronises on line beginnings.
*/

PRIVATE void HTMIME_put_character ARGS2(HTStream *, me, char, c)
{
    if (me->state == MIME_TRANSPARENT) {
    	(*me->targetClass.put_character)(me->target, c);/* MUST BE FAST */
	return;
    }
    
    /* This slightly simple conversion just strips CR and turns LF to
    ** newline. On unix LF is \n but on Mac \n is CR for example.
    ** See NetToText for an implementation which preserves single CR or LF.
    */
    if (me->net_ascii) {
        c = FROMASCII(c);
	if (c == CR) return;
	else if (c == LF) c = '\n';
    }
    
    switch(me->state) {

    case MIME_IGNORE:
    	return;

    case MIME_TRANSPARENT:		/* Not reached see above */
    	(*me->targetClass.put_character)(me->target, c);
	return;
	
    case MIME_NET_ASCII:
    	(*me->targetClass.put_character)(me->target, c); /* MUST BE FAST */
	return;

    case MIME_PROBE_BODY: {
        unsigned int length = ++me->prefix_length;
        unsigned int i;

        me->prefix[length - 1] = c;
        if (length <= sizeof(hunk_header)) {
            if (!memcmp(me->prefix, hunk_header, length)) {
                if (length == sizeof(hunk_header)) {
                    me->format = WWW_BINARY;
                    HTMIME_start_body(me);
                }
                return;
            }
            for (i = 0; i < sizeof(iff_groups) / sizeof(iff_groups[0]); ++i) {
                if (!memcmp(me->prefix, iff_groups[i], length))
                    return;
            }
            HTMIME_start_body(me);
        } else if (length == IFF_HEADER_SIZE) {
            if (iff_header_valid(me))
                me->format = WWW_BINARY;
            HTMIME_start_body(me);
        }
        return;
    }

    case NEWLINE:
	if (c != '\n' && WHITE(c)) {		/* Folded line */
	    me->state = me->fold_state;	/* pop state before newline */
	    break;
	}
	
	/*	else Falls through */
	
    case BEGINNING_OF_LINE:
        switch(c) {
	case 'c':
	case 'C':
	    me->check_pointer = "ontent-";
	    me->if_ok = CONTENT_;
	    me->state = CHECK;
	    break;
	case 'l':
        case 'L':
          me->check_pointer = "ocation:";
          me->if_ok = LOCATION;
          me->state = CHECK;
          if (TRACE)
            fprintf (stderr,
                     "[MIME] Got L at beginning of line\n");
          break;

	case '\n':			/* Blank line: End of Header! */
            if (me->targetRep == WWW_PRESENT && !dump_output_immediately &&
                !me->sink && !me->net_ascii &&
                (me->format == WWW_PLAINTEXT || me->format == WWW_HTML))
                me->state = MIME_PROBE_BODY;
            else
                HTMIME_start_body(me);
	    break;
	    
	default:
	   goto bad_field_name;
	   break;
	   
	} /* switch on character */
        break;
	
    case CHECK:				/* Check against string */
        if (TOLOWER(c) == *(me->check_pointer)++) {
	    if (!*me->check_pointer) me->state = me->if_ok;
	} else {		/* Error */
	    if (TRACE) fprintf(stderr,
	    	"HTMIME: Bad character `%c' found where `%s' expected\n",
		c, me->check_pointer - 1);
	    goto bad_field_name;
	}
	break;
	
    case CONTENT_:
	if (TRACE)
           fprintf (stderr,
                 "[MIME] in case CONTENT_\n");
        switch(c) {
        case 't':
        case 'T':
          me->state = CONTENT_T;
          if (TRACE)
            fprintf (stderr,
                     "[MIME] Was CONTENT_, found T, state now CONTENT_T\n");
          break;

        case 'e':
        case 'E':
          me->check_pointer = "ncoding:";
          me->if_ok = CONTENT_ENCODING;
          me->state = CHECK;
          if (TRACE)
            fprintf (stderr,
                     "[MIME] Was CONTENT_, found E, checking for 'ncoding:'\n");
          break;

        case 'l':
        case 'L':
          me->check_pointer = "ength:";
          me->if_ok = CONTENT_LENGTH;
          me->state = CHECK;
          if (TRACE)
            fprintf (stderr,
                     "[MIME] Was CONTENT_, found L, checking for 'ength:'\n");
          break;

        default:
          if (TRACE)
            fprintf (stderr,
                     "[MIME] Was CONTENT_, found nothing; bleah\n");
          goto bad_field_name;

        } /* switch on character */
      break;

    case CONTENT_T:
      if (TRACE)
        fprintf (stderr,
                 "[MIME] in case CONTENT_T\n");
      switch(c) {
	case 'r':
	case 'R':
	    me->check_pointer = "ansfer-encoding:";
	    me->if_ok = CONTENT_TRANSFER_ENCODING;
	    me->state = CHECK;
	    break;
	    
	case 'y':
	case 'Y':
	    me->check_pointer = "pe:";
	    me->if_ok = CONTENT_TYPE;
	    me->state = CHECK;
	    break;
	    
	default:
	    goto bad_field_name;
	    
	} /* switch on character */
	break;
	
    case CONTENT_TYPE:
    case CONTENT_TRANSFER_ENCODING:
    case CONTENT_ENCODING:
    case CONTENT_LENGTH:
    case LOCATION:
        me->field = me->state;		/* remember it */
	me->state = SKIP_GET_VALUE;
				/* Fall through! */
    case SKIP_GET_VALUE:
    	if (c == '\n') {
	   me->fold_state = me->state;
	   me->state = NEWLINE;
	   break;
	}
	if (WHITE(c)) break;	/* Skip white space */
	
	me->value_pointer = me->value;
	me->state = GET_VALUE;   
	/* Fall through to store first character */
	
    case GET_VALUE:
	if ((me->field == CONTENT_TYPE && c == '\n') ||
	    (me->field != CONTENT_TYPE && WHITE(c))) { /* End of field/token */
	    *me->value_pointer = 0;
	    switch (me->field) {
	    case CONTENT_TYPE:
                HTMIME_content_type(me);
                break;
	    case CONTENT_TRANSFER_ENCODING:
	        me->encoding = HTAtom_for(me->value);
		break;
            case CONTENT_ENCODING:
		me->compression_encoding=0;
                StrAllocCopy(me->compression_encoding, me->value);
		
                if (TRACE)
                  fprintf (stderr,
                       "[MIME_put_char] Picked up compression encoding '%s'\n",
                        me->compression_encoding);
              break;
	    case CONTENT_LENGTH:
                me->content_length = atoi (me->value);
                /* This is TEMPORARY. */
                loading_length = me->content_length;
                if (TRACE)
                  fprintf (stderr,
                         "[MIME_put_char] Picked up content length '%d'\n",
                         me->content_length);
                break;
	    case LOCATION:
		StrAllocCopy(redirecting_url, me->value);
                if (TRACE)
                   fprintf(stderr,
                     "[MIME_put_char] Picked up location '%s'\n", me->value);
                break;
	    default:		/* Should never get here */
	    	break;
	    }
	} else {
	    if (me->value_pointer < me->value + VALUE_SIZE - 1) {
	        *me->value_pointer++ = c;
		break;
	    } else {
	        goto value_too_long;
	    }
	}
	/* Fall through */
	
    case JUNK_LINE:
        if (c == '\n') {
	    me->state = NEWLINE;
	    me->fold_state = me->state;
	}
	break;
	
	
    } /* switch on state*/
    
    return;
    
value_too_long:
    if (TRACE) fprintf(stderr,
    	"HTMIME: *** Syntax error. (string too long)\n");
    
bad_field_name:				/* Ignore it */
    me->state = JUNK_LINE;
    return;
    
}



/*	String handling
**	---------------
**
**	Strings must be smaller than this buffer size.
*/
PRIVATE void HTMIME_put_string ARGS2(HTStream *, me, CONST char*, s)
{
    CONST char * p;

	if(TRACE)	{
		fprintf(stderr, "MIME:  %s\n", s);
	}

    if (me->state == MIME_TRANSPARENT)		/* Optimisation */
        (*me->targetClass.put_string)(me->target,s);
    else if (me->state != MIME_IGNORE)
        for (p=s; *p; p++)
	    HTMIME_put_character(me, *p);
}


/*	Buffer write.  Buffers can (and should!) be big.
**	------------
*/
PRIVATE void HTMIME_write ARGS3(HTStream *, me, CONST char*, s, int, l)
{
    CONST char * p;

        if(TRACE)       {
                fprintf(stderr, "MIME:  %s\n", s);
        }

    if (me->state == MIME_TRANSPARENT)		/* Optimisation */
        (*me->targetClass.put_block)(me->target, s, l);
    else
        for (p=s; p < s+l; p++)
	    HTMIME_put_character(me, *p);
}




/*	Free an HTML object
**	-------------------
**
*/
PRIVATE void HTMIME_free ARGS1(HTStream *, me)
{
    /* A short or empty body can finish before the format probe is complete. */
    if (me->state == MIME_PROBE_BODY)
        HTMIME_start_body(me);
    if (me->target) (*me->targetClass._free)(me->target);
    free(me);
}

/*	End writing
*/

PRIVATE void HTMIME_abort ARGS2(HTStream *, me, HTError, e)
{
    if (me->target) (*me->targetClass._abort)(me->target, e);
    free(me);
}



/*	Structured Object Class
**	-----------------------
*/
PRIVATE CONST HTStreamClass HTMIME =
{		
	"MIMEParser",
	HTMIME_free,
	HTMIME_abort,
	HTMIME_put_character,
	HTMIME_put_string,
	HTMIME_write
}; 


/*	Subclass-specific Methods
**	-------------------------
*/

PUBLIC HTStream* HTMIMEConvert ARGS3(
	HTPresentation *,	pres,
	HTParentAnchor *,	anchor,
	HTStream *,		sink)
{
    HTStream* me;
    
    me = (HTStream *)malloc(sizeof(*me));
    if (me == NULL) outofmem(__FILE__, "HTML_new");
    me->isa = &HTMIME;       

    me->sink = 		sink;
    me->anchor = 	anchor;
    me->target = 	NULL;
    me->content_length = 0;
    me->prefix_length = 0;
    me->state = 	BEGINNING_OF_LINE;
    /*
     *	Sadly enough, change this to always default to WWW_HTML
     *	to parse all text as HTML for the users.
     *  GAB 06-30-94
     *	Thanks to Robert Rowland robert@cyclops.pei.edu
     *
     *	After discussion of the correct handline, should be application/octet-
     *		stream or unknown; causing servers to send a correct content
     *		type.
     *
     *  The consequence of using WWW_UNKNOWN is that you end up downloading
     *  as a binary file what 99.9% of the time is an HTML file, which should
     *  have been rendered or displayed.  So sadly enough, I'm changing it
     *  back to WWW_HTML, and it will handle the situation like Mosaic does,
     *  and as Robert Rowland suggested, because being functionally correct
     *  99.9% of the time is better than being technically correct but
     *  functionally nonsensical. - FM
     *//***
    me->format = 	WWW_UNKNOWN;
        ***/
    me->format = 	WWW_HTML;
    me->targetRep = 	pres->rep_out;
    me->boundary = 	0;		/* Not set yet */
    me->net_ascii = 	NO;	/* Local character set */
    return me;
}

PUBLIC HTStream* HTNetMIME ARGS3(
	HTPresentation *,	pres,
	HTParentAnchor *,	anchor,
	HTStream *,		sink)
{
    HTStream* me = HTMIMEConvert(pres,anchor, sink);
    if (!me) return NULL;
    
    me->net_ascii = YES;
    return me;
}


