#include "HTUtils.h"
#include "HTChunk.h"
#include "HTFormat.h"
#include "HTPlain.h"
#include "HTML.h"

static const char heading[] = "TABLE OF CONTENTS";

struct AutoDocEntry {
    struct AutoDocEntry *next;
    unsigned number;
    int anchored;
    char *name;
};

struct _HTStream {
    const HTStreamClass *isa;
    HTParentAnchor *anchor;
    HTStream *target;
    char prefix[sizeof(heading)];
    size_t prefix_length;
    HTChunk *line;
    struct AutoDocEntry *entries;
    unsigned count;
    int in_contents;
    int see_also_indent;
    int after_cr;
};

static const char *name_end(const char *text)
{
    while (isalnum((unsigned char)*text) ||
           (*text && strchr("_-./", *text)))
        ++text;
    return text;
}

static struct AutoDocEntry *find_entry(HTStream *me, const char *name,
                                     size_t length, int qualified)
{
    struct AutoDocEntry *entry, *match = NULL;

    for (entry = me->entries; entry; entry = entry->next) {
        const char *key = qualified ? entry->name : strrchr(entry->name, '/') + 1;

        if (strlen(key) == length && !strncmp(name, key, length)) {
            if (match)
                return NULL; /* Keep ambiguous short names as text. */
            match = entry;
        }
    }
    return match;
}

static struct AutoDocEntry *add_entry(HTStream *me, const char *name, size_t length)
{
    struct AutoDocEntry *entry = find_entry(me, name, length, 1);

    if (!entry) {
        entry = calloc(1, sizeof(*entry));
        if (!entry)
            outofmem(__FILE__, "AutoDoc entry");
        entry->name = malloc(length + 1);
        if (!entry->name)
            outofmem(__FILE__, "AutoDoc entry name");
        memcpy(entry->name, name, length);
        entry->name[length] = '\0';
        entry->number = ++me->count;
        entry->next = me->entries;
        me->entries = entry;
    }
    return entry;
}

static void put_html(HTStream *target, const char *text, const char *end)
{
    for (; text < end; ++text) {
        switch (*text) {
        case '&': target->isa->put_string(target, "&amp;"); break;
        case '<': target->isa->put_string(target, "&lt;"); break;
        case '>': target->isa->put_string(target, "&gt;"); break;
        default:  target->isa->put_character(target, *text); break;
        }
    }
}

static void put_link(HTStream *target, const struct AutoDocEntry *entry,
                     const char *start, const char *end)
{
    char tag[48];

    sprintf(tag, "<a href=\"#autodoc-%u\">", entry->number);
    target->isa->put_string(target, tag);
    put_html(target, start, end);
    target->isa->put_string(target, "</a>");
}

static void put_references(HTStream *me, const char *line)
{
    const char *start = line;
    const char *end;

    while (*line) {
        const char *key_end;
        struct AutoDocEntry *entry;

        end = name_end(line);
        if (end == line) {
            ++line;
            continue;
        }
        key_end = end;
        while (key_end > line && key_end[-1] == '.')
            --key_end;
        entry = find_entry(me, line, key_end - line,
                           memchr(line, '/', key_end - line) != NULL);
        if (entry) {
            const char *label_end = key_end;

            if (label_end[0] == '(' && label_end[1] == ')')
                label_end += 2;
            put_html(me->target, start, line);
            put_link(me->target, entry, line, label_end);
            start = end = label_end;
        }
        line = end;
    }
    put_html(me->target, start, line);
}

static const char *skip_indent(const char *line, int *width)
{
    if (width)
        *width = 0;
    while (*line == ' ' || *line == '\t') {
        if (width)
            *width += *line == '\t' ? 8 - *width % 8 : 1;
        ++line;
    }
    return line;
}

/* Tab expansion can leave a section's text at the same indent as its heading. */
static int section_heading(const char *text)
{
    if (*text < 'A' || *text > 'Z')
        return 0;
    while (*text && (strchr(" \t-/0123456789", *text) ||
                     (*text >= 'A' && *text <= 'Z')))
        ++text;
    return !*text;
}

static void render_line(HTStream *me, const char *line)
{
    int indent;
    const char *start = skip_indent(line, &indent);
    const char *end = name_end(start);
    const char *rest = skip_indent(end, NULL);
    const char *repeat_end = name_end(rest);
    size_t length = end - start;
    const char *slash = memchr(start, '/', length);
    int entry_name = slash && slash != start && slash + 1 < end;
    int entry_header = entry_name && rest != end &&
        repeat_end - rest == end - start && !strncmp(start, rest, length) &&
        !*skip_indent(repeat_end, NULL);
    struct AutoDocEntry *entry;

    if (me->in_contents && *start) {
        if (entry_name && !*rest) {
            entry = add_entry(me, start, length);
            put_html(me->target, line, start);
            put_link(me->target, entry, start, end);
            put_html(me->target, end, rest);
            goto newline;
        }
        me->in_contents = 0;
    } else if (me->in_contents && me->entries) {
        me->in_contents = 0;
    }

    if (entry_header) {
        me->see_also_indent = -1;
        entry = find_entry(me, start, length, 1);
        if (entry && !entry->anchored) {
            char tag[48];

            sprintf(tag, "<a name=\"autodoc-%u\"></a>", entry->number);
            me->target->isa->put_string(me->target, tag);
            entry->anchored = 1;
        }
    }
    if (*start && (indent < me->see_also_indent ||
                   (indent == me->see_also_indent && section_heading(start))))
        me->see_also_indent = -1;
    if (me->see_also_indent >= 0) {
        put_references(me, line);
    } else {
        const char *line_end = line + strlen(line);

        if (!strncmp(start, "SEE ALSO", 8) &&
            !*skip_indent(start + 8, NULL))
            me->see_also_indent = indent;
        put_html(me->target, line, line_end);
    }

newline:
    me->target->isa->put_character(me->target, '\n');
}

static void finish_line(HTStream *me)
{
    HTChunkTerminate(me->line);
    render_line(me, me->line->data);
    me->line->size = 0;
}

static void start_plain(HTStream *me)
{
    me->target = HTPlainPresent(NULL, me->anchor, NULL);
    me->target->isa->put_block(me->target, me->prefix, me->prefix_length);
}

static void autodoc_block(HTStream *me, const char *data, int length)
{
    const size_t heading_length = sizeof(heading) - 1;

    while (length > 0 && !me->target) {
        char ch = *data++;
        size_t pos = me->prefix_length++;

        --length;
        me->prefix[pos] = ch;
        if (pos == heading_length && (ch == '\n' || ch == '\r')) {
            /* Use the outer stream's original text for resize replay. */
            me->target = HTMLPresent(NULL, me->anchor, NULL);
            me->target->isa->put_string(me->target,
                "<html><head><title>AutoDoc</title></head><body>"
                "<pre>TABLE OF CONTENTS\n");
            me->in_contents = 1;
            me->after_cr = ch == '\r';
            me->line = HTChunkCreate(256);
        } else if (pos == heading_length || ch != heading[pos]) {
            start_plain(me);
        }
    }
    if (!me->target || length <= 0)
        return;
    if (!me->line) {
        me->target->isa->put_block(me->target, data, length);
        return;
    }
    while (length-- > 0) {
        unsigned char ch = *data++;

        if (ch == '\r' || ch == '\f' || (ch == '\n' && !me->after_cr))
            finish_line(me);
        else if (ch >= ' ' || ch == '\t')
            HTChunkPutc(me->line, ch);
        me->after_cr = ch == '\r';
    }
}

static void autodoc_character(HTStream *me, char ch)
{
    autodoc_block(me, &ch, 1);
}

static void autodoc_string(HTStream *me, const char *data)
{
    autodoc_block(me, data, strlen(data));
}

static void free_autodoc(HTStream *me)
{
    while (me->entries) {
        struct AutoDocEntry *entry = me->entries;

        me->entries = entry->next;
        free(entry->name);
        free(entry);
    }
    if (me->line)
        HTChunkFree(me->line);
    free(me);
}

static void autodoc_finish(HTStream *me)
{
    if (!me->target)
        start_plain(me);
    if (me->line) {
        if (me->line->size)
            finish_line(me);
        me->target->isa->put_string(me->target, "</pre></body></html>");
    }
    me->target->isa->_free(me->target);
    free_autodoc(me);
}

static void autodoc_abort(HTStream *me, HTError error)
{
    if (me->target)
        me->target->isa->_abort(me->target, error);
    free_autodoc(me);
}

static const HTStreamClass autodoc_class = {
    "AutoDoc detection", autodoc_finish, autodoc_abort,
    autodoc_character, autodoc_string, autodoc_block
};

HTStream *HTAutoDocPresent(HTPresentation *pres, HTParentAnchor *anchor,
                          HTStream *sink)
{
    HTStream *me = calloc(1, sizeof(*me));

    if (!me)
        return HTPlainPresent(pres, anchor, sink);
    me->isa = &autodoc_class;
    me->anchor = anchor;
    me->see_also_indent = -1;
    return me;
}
