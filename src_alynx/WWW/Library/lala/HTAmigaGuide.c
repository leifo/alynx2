#include "HTUtils.h"
#include "HTAmigaGuide.h"
#include "HTChunk.h"
#include "HTFile.h"
#include "HTParse.h"
#include "LYUtils.h"

struct _HTStream {
    const HTStreamClass *isa;
};

struct GuideNode {
    char *name;
    char *title;
    char *local_title;
    char *prev;
    char *next;
    char *toc;
    int is_entry;
    long start;
    long end;
};

static int guide_suffix(const char *path, size_t length)
{
    return length >= 6 && !strncasecomp(path + length - 6, ".guide", 6);
}

/* The database directive must be on the first nonblank line. */
static int has_guide_header(FILE *file)
{
    static const char header[] = "@database";
    char prefix[512];
    size_t i, length, line_start = 0;

    if (fseek(file, 0, SEEK_SET) != 0)
        return 0;
    length = fread(prefix, 1, sizeof(prefix), file);
    rewind(file);
    for (i = 0; i < length; ++i) {
        char ch = prefix[i];

        if (ch == '\n' || ch == '\r')
            line_start = i + 1;
        else if (ch != ' ' && ch != '\t')
            break;
    }
    return i == line_start && length - i >= sizeof(header) &&
        !strncasecomp(prefix + i, header, sizeof(header) - 1) &&
        (prefix[i + sizeof(header) - 1] == ' ' ||
         prefix[i + sizeof(header) - 1] == '\t');
}

static int read_line(FILE *file, HTChunk *line)
{
    int byte;

    line->size = 0;
    while ((byte = fgetc(file)) != EOF) {
        if (byte == '\r') {
            byte = fgetc(file);
            if (byte != EOF && byte != '\n')
                ungetc(byte, file);
            byte = '\n';
        }
        HTChunkPutc(line, byte ? (char)byte : ' ');
        if (byte == '\n')
            break;
    }
    if (!line->size)
        return 0;
    HTChunkTerminate(line);
    return 1;
}

/* Take a quoted or bare AmigaGuide word, decoding escaped quotes. */
static char *word(char **input)
{
    char *read = *input, *start, *write;
    int quoted;

    while (isspace((unsigned char)*read))
        ++read;
    quoted = *read == '"';
    start = write = read += quoted;
    while (*read && (quoted ? *read != '"' : !isspace((unsigned char)*read))) {
        if (quoted && *read == '\\' && (read[1] == '"' || read[1] == '\\'))
            ++read;
        *write++ = *read++;
    }
    *input = read + (*read != '\0');
    *write = '\0';
    return start;
}

static void clear_node(struct GuideNode *node)
{
    free(node->name);
    free(node->title);
    free(node->local_title);
    free(node->prev);
    free(node->next);
    free(node->toc);
    memset(node, 0, sizeof(*node));
}

/* Keep only the selected node's offsets and metadata in memory. */
static int find_node(FILE *file, HTChunk *line, const char *wanted,
                     struct GuideNode *node, char **guide_title)
{
    int database = 0, in_node = 0, capture = 0;
    int entry_is_main = 0;
    long entry_start = -1;
    long offset;

    while ((offset = ftell(file)) >= 0 && read_line(file, line)) {
        char *payload = line->data + 1;
        char *command;

        if (line->data[0] != '@' || !isalpha((unsigned char)*payload))
            continue;
        command = word(&payload);
        if (!strcasecomp(command, "DATABASE")) {
            database = 1;
        } else if (!strcasecomp(command, "NODE")) {
            char *name = word(&payload);
            long start = ftell(file);
            int is_main = !strcasecomp(name, "MAIN");
            int is_entry = *name && (entry_start < 0 || (is_main && !entry_is_main));

            if (capture)
                node->end = offset;
            if (is_entry) {
                entry_start = start;
                entry_is_main = is_main;
            }
            in_node = 1;
            capture = *name && (wanted ? !node->name && !strcasecomp(name, wanted) :
                is_entry);
            if (capture) {
                clear_node(node);
                StrAllocCopy(node->name, name);
                StrAllocCopy(node->title, word(&payload));
                node->start = start;
                node->end = -1;
            }
        } else if (!strcasecomp(command, "ENDNODE")) {
            if (capture)
                node->end = offset;
            capture = in_node = 0;
        } else if (!strcasecomp(command, "TITLE")) {
            if (capture) {
                StrAllocCopy(node->local_title, word(&payload));
            } else if (!in_node) {
                StrAllocCopy(*guide_title, word(&payload));
            }
        } else if (capture && !strcasecomp(command, "PREV")) {
            StrAllocCopy(node->prev, word(&payload));
        } else if (capture && !strcasecomp(command, "NEXT")) {
            StrAllocCopy(node->next, word(&payload));
        } else if (capture && !strcasecomp(command, "TOC")) {
            StrAllocCopy(node->toc, word(&payload));
        }
    }
    if (capture)
        node->end = offset;
    node->is_entry = node->start == entry_start;
    return database && node->name && node->start >= 0 && node->end >= node->start;
}

static void put_html(HTStream *stream, const char *text, size_t length)
{
    size_t i;

    for (i = 0; i < length; ++i) {
        const char *entity = NULL;

        switch (text[i]) {
        case '<': entity = "&lt;"; break;
        case '>': entity = "&gt;"; break;
        case '&': entity = "&amp;"; break;
        case '"': entity = "&quot;"; break;
        }
        if (entity)
            stream->isa->put_string(stream, entity);
        else
            stream->isa->put_character(stream, text[i]);
    }
}

static void put_link(HTStream *stream, const char *base, const char *label,
                     char *target)
{
    char *separator = strrchr(target, '/');
    char *resolved = NULL, *escaped;

    if (separator) {
        *separator++ = '\0';
        /* AmigaGuide's file/node syntax names a local guide. */
        if (!*target || strstr(target, "://") || !strncmp(target, "//", 2)) {
            put_html(stream, label, strlen(label));
            return;
        }
        if (strchr(target, ':')) {
            LYAmigaFileURL(&resolved, target);
        } else {
            escaped = HTEscape(target, URL_PATH);
            resolved = HTParse(escaped, base, PARSE_ALL);
            free(escaped);
        }
        target = separator;
    }
    if (!*target) {
        put_html(stream, label, strlen(label));
    } else {
        const char *file = resolved ? resolved : base;

        escaped = HTEscape(target, URL_XALPHAS);
        stream->isa->put_string(stream, "<a href=\"");
        put_html(stream, file, strlen(file));
        stream->isa->put_string(stream, "?node=");
        stream->isa->put_string(stream, escaped);
        stream->isa->put_string(stream, "\">");
        put_html(stream, label, strlen(label));
        stream->isa->put_string(stream, "</a>");
        free(escaped);
    }
    free(resolved);
}

static void render_line(HTStream *stream, const char *base, char *line)
{
    char *start, *end, *label, *action;

    if (*line == '@' && isalpha((unsigned char)line[1]))
        return;
    while ((start = strstr(line, "@{")) && (end = strchr(start + 2, '}'))) {
        int quoted_label;

        put_html(stream, line, start - line);
        *end = '\0';
        line = start + 2;
        while (isspace((unsigned char)*line))
            ++line;
        quoted_label = *line == '"';
        label = word(&line);
        action = word(&line);
        if (*label && !strcasecomp(action, "LINK")) {
            put_link(stream, base, label, word(&line));
        } else if (*action && quoted_label) {
            /* Keep link captions readable for unsupported action commands. */
            put_html(stream, label, strlen(label));
        } else if (!strcasecomp(label, "B")) {
            stream->isa->put_string(stream, "<b>");
        } else if (!strcasecomp(label, "UB")) {
            stream->isa->put_string(stream, "</b>");
        } else if (!strcasecomp(label, "U")) {
            stream->isa->put_string(stream, "<u>");
        } else if (!strcasecomp(label, "UU")) {
            stream->isa->put_string(stream, "</u>");
        }
        line = end + 1;
    }
    put_html(stream, line, strlen(line));
}

static int render_guide(FILE *file, const char *filename, const char *wanted,
                        HTParentAnchor *anchor, HTFormat format, HTStream *sink)
{
    char *base = NULL, *guide_title = NULL;
    const char *title, *document_title, *guide_label;
    struct GuideNode node = {0};
    HTChunk *line;
    HTStream *stream;
    int status = HT_NOT_LOADED;

    if (format != WWW_PRESENT)
        return HTParseFile(WWW_PLAINTEXT, format, anchor, file, sink);

    line = HTChunkCreate(512);
    if (!find_node(file, line, wanted, &node, &guide_title) ||
        fseek(file, node.start, SEEK_SET) != 0)
        goto done;
    stream = HTStreamStack(WWW_HTML, format, sink, anchor);
    if (!stream)
        goto done;

    LYAmigaFileURL(&base, filename);
    guide_label = guide_title && *guide_title ? guide_title : (const char *)FilePart(filename);
    if (node.local_title && *node.local_title) {
        title = document_title = node.local_title;
    } else {
        title = *node.title ? node.title : node.name;
        if (guide_title && *guide_title)
            document_title = guide_label;
        else
            document_title = *node.title ? node.title : guide_label;
    }
    stream->isa->put_string(stream, "<html><head><title>");
    put_html(stream, document_title, strlen(document_title));
    stream->isa->put_string(stream, " - ");
    put_html(stream, node.name, strlen(node.name));
    stream->isa->put_string(stream, "</title></head><body><h1>");
    put_html(stream, title, strlen(title));
    stream->isa->put_string(stream, "</h1><pre>");
    while (ftell(file) < node.end && read_line(file, line))
        render_line(stream, base, line->data);
    stream->isa->put_string(stream, "</pre><p>");
    if (node.prev && *node.prev)
        put_link(stream, base, "Previous", node.prev);
    if (node.toc && *node.toc) {
        if (node.prev && *node.prev)
            stream->isa->put_string(stream, " | ");
        put_link(stream, base, "Contents", node.toc);
    } else if (strcasecomp(node.name, "MAIN")) {
        char main_node[] = "MAIN";

        if (node.prev && *node.prev)
            stream->isa->put_string(stream, " | ");
        put_link(stream, base, "Contents", main_node);
    }
    if (node.next && *node.next) {
        if ((node.prev && *node.prev) || (node.toc && *node.toc) ||
            strcasecomp(node.name, "MAIN"))
            stream->isa->put_string(stream, " | ");
        put_link(stream, base, "Next", node.next);
    }
    stream->isa->put_string(stream, "</p></body></html>");
    stream->isa->_free(stream);
    anchor->is_guide_entry = node.is_entry;
    StrAllocCopy(anchor->guide_title, guide_label);
    StrAllocCopy(anchor->guide_node_title, title);
    status = HT_LOADED;

done:
    HTChunkFree(line);
    clear_node(&node);
    free(guide_title);
    free(base);
    return status;
}

int HTTryAmigaGuide(const char *address, const char *path,
                   HTParentAnchor *anchor, HTFormat format, HTStream *sink,
                   int *status)
{
    int named_guide = guide_suffix(path, strcspn(path, "?"));
    const char *query = strchr(address, '?');
    char *base = NULL, *filename, *wanted = NULL;
    FILE *file;

    /* Node URLs must be opened without their query string. */
    if (query ? strncmp(query, "?node=", 6) != 0 : !named_guide)
        return 0;
    if (query) {
        StrAllocCopy(wanted, query + 6);
        HTUnEscape(wanted);
    }
    StrAllocCopy(base, address);
    base[strcspn(base, "?#")] = '\0';
    filename = HTLocalName(base);
    REQoff();
    file = fopen(filename, "r");
    REQon();
    *status = HT_NOT_LOADED;
    if (file) {
        if (named_guide || has_guide_header(file))
            *status = render_guide(file, filename, wanted, anchor, format, sink);
        fclose(file);
    }
    free(wanted);
    free(filename);
    free(base);
    return 1;
}

int HTTryAmigaGuideContent(FILE *file, const char *filename,
                          HTParentAnchor *anchor, HTFormat format, HTStream *sink)
{
    int result;

    if (format != WWW_PRESENT || !has_guide_header(file))
        return 0;
    result = render_guide(file, filename, NULL, anchor, format, sink);
    if (result != HT_LOADED)
        rewind(file);
    return result == HT_LOADED;
}
