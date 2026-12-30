/* Native Markdown presentation. Cache the original bytes, not generated
 * markup. The original anchor remains the base for relative URLs. */
#define HTSTREAM_INTERNAL
#include "HTUtils.h"
#include "HTFormat.h"
#include "HTPlain.h"
#include "HTML.h"
#include "md4c-html.h"

extern HTStream *MarkdownHTML(HTParentAnchor *);
extern HTStream *MarkdownCache(HTParentAnchor *, HTStream *);

#define INPUT_LIMIT (512UL * 1024)
#define HTML_LIMIT (2UL * 1024 * 1024)
#define MAX_HEADINGS 128

struct Buffer {
    char *data;
    size_t size, capacity;
    int failed;
};

struct _HTStream {
    const HTStreamClass *isa;
    HTParentAnchor *anchor;
    HTStream *plain;
    struct Buffer input;
};

static void append(struct Buffer *b, const char *s, size_t n, size_t limit)
{
    size_t needed;
    if (b->failed || !n)
        return;
    if (n > limit - b->size) {
        b->failed = 1;
        return;
    }
    needed = b->size + n;
    if (needed > b->capacity) {
        size_t capacity = b->capacity ? b->capacity : 2048;
        char *data;
        while (capacity < needed)
            capacity *= 2;
        data = realloc(b->data, capacity + 1);
        if (!data) {
            b->failed = 1;
            return;
        }
        b->data = data;
        b->capacity = capacity;
    }
    memcpy(b->data + b->size, s, n);
    b->size = needed;
    b->data[needed] = 0;
}

static void output(const MD_CHAR *s, MD_SIZE n, void *ctx)
{
    append((struct Buffer *)ctx, s, n, HTML_LIMIT);
}

static void plain_text(HTStream *me)
{
    me->plain = HTPlainPresent(NULL, me->anchor, NULL);
    if (me->input.size)
        me->plain->isa->put_block(me->plain, me->input.data, me->input.size);
    FREE(me->input.data);
}

static void block(HTStream *me, const char *s, int n)
{
    if (n <= 0)
        return;
    if (!me->plain) {
        append(&me->input, s, (size_t)n, INPUT_LIMIT);
        if (!me->input.failed)
            return;
        plain_text(me);
    }
    me->plain->isa->put_block(me->plain, s, n);
}

static void character(HTStream *me, int value)
{
    char c = (char)value;
    block(me, &c, 1);
}

static void string_data(HTStream *me, const char *s)
{
    block(me, s, (int)strlen(s));
}

/* Only examine MD4C's own tags. MD_FLAG_NOHTML escapes embedded HTML.
 * Labels keep escaped entities but discard inline markup (including links). */
struct Heading {
    const char *start;
    char label[128], id[96];
};

static void heading(struct Heading *list, int count, const char *p, const char *end)
{
    struct Heading *h = list + count;
    char base[80];
    int i, tag = 0, suffix = 0;
    size_t n = 0, k = 0;
    while (p < end && n < sizeof(h->label)-1) {
        unsigned char c = (unsigned char)*p++;
        if (c == '<')
            tag = 1;
        if (!tag) {
            h->label[n++] = (char)c;
            if (k < sizeof(base)-1) {
                if (c >= 'A' && c <= 'Z')
                    c += 'a'-'A';
                if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                    c == '_' || c == '-')
                    base[k++] = (char)c;
                else if (c == ' ' && k && base[k-1] != '-')
                    base[k++] = '-';
            }
        }
        if (c == '>')
            tag = 0;
    }
    /* Drop any incomplete final UTF-8 character in a shortened label. */
    if (p < end && ((unsigned char)*p & 0xc0) == 0x80) {
        while (n && ((unsigned char)h->label[n-1] & 0xc0) == 0x80)
            --n;
        if (n) --n;
    }
    h->label[n] = 0;
    if (!n)
        sprintf(h->label, "Section %d", count+1);
    base[k] = 0;
    if (!k)
        strcpy(base, "section");
    strcpy(h->id, base);
    for (i = 0; i < count; ++i) {
        if (!strcmp(h->id, list[i].id)) {
            sprintf(h->id, "%s-%d", base, ++suffix);
            i = -1;
        }
    }
}

static void emit(HTStream *html, const char *s)
{
    html->isa->put_string(html, s);
}

static void render(HTParentAnchor *anchor, const char *body)
{
    struct Heading *list = NULL;
    const char *p = body;
    HTStream *html = MarkdownHTML(anchor);
    int count = 0, i;
    while (count < MAX_HEADINGS && (p = strstr(p, "<h")) != NULL) {
        const char *end;
        p += 2;
        if (*p < '1' || *p > '6' || p[1] != '>')
            continue;
        end = strstr(p+2, "</h");
        if (!end)
            break;
        if (!(count % 8)) {
            struct Heading *more = realloc(list, (count+8)*sizeof(*list));
            if (!more)
                break;
            list = more;
        }
        list[count].start = p-2;
        heading(list, count, p+2, end);
        ++count;
        p = end;
    }
    emit(html, "<html><head><title>");
    emit(html, count ? list[0].label : "Markdown");
    emit(html, "</title></head><body>");
    if (count > 1) {
        emit(html, "<p><b>Contents</b> ");
        for (i = 0; i < count; ++i) {
            if (i) emit(html, " | ");
            emit(html, "<a href=\"#");
            emit(html, list[i].id);
            emit(html, "\">");
            emit(html, list[i].label);
            emit(html, "</a>");
        }
        emit(html, "</p>");
    }
    p = body;
    for (i = 0; i < count; ++i) {
        const char *start = list[i].start;
        html->isa->put_block(html, p, (int)(start+3-p));
        emit(html, " id=\"");
        emit(html, list[i].id);
        emit(html, "\"");
        p = start+3;
    }
    emit(html, p);
    emit(html, "</body></html>");
    free(list);
    html->isa->_free(html);
}

static void finish(HTStream *me)
{
    if (!me->plain) {
        struct Buffer html = {0};
        int rc = md_html(me->input.data ? me->input.data : "", me->input.size,
                         output, &html, MD_FLAG_NOHTML | MD_FLAG_TABLES |
                         MD_FLAG_PERMISSIVEURLAUTOLINKS, MD_HTML_FLAG_SKIP_UTF8_BOM);
        if (rc || html.failed) {
            FREE(html.data);
            plain_text(me);
        } else {
            FREE(me->input.data);
            render(me->anchor, html.data ? html.data : "");
            FREE(html.data);
        }
    }
    if (me->plain)
        me->plain->isa->_free(me->plain);
    free(me);
}

static void cancel(HTStream *me, HTError error)
{
    if (me->plain)
        me->plain->isa->_abort(me->plain, error);
    FREE(me->input.data);
    free(me);
}

static const HTStreamClass markdown_class = {
    "Markdown", finish, cancel, character, string_data, block
};

HTStream *HTMarkdownPresent(HTPresentation *pres, HTParentAnchor *anchor,
                            HTStream *sink)
{
    HTStream *me = calloc(1, sizeof(*me));
    if (!me)
        return HTPlainPresent(pres, anchor, sink);
    me->isa = &markdown_class;
    me->anchor = anchor;
    return MarkdownCache(anchor, me);
}
