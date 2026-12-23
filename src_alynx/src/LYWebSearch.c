#include "LYWebSearch.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define QUERY_TOKEN "{query}"
#define TEMPLATE_MAX 384

struct SearchEngine {
    char *name;
    const char *url;
    const char *post_template;
};

static struct SearchEngine engines[LY_WEB_SEARCH_MAX];
static int engine_count, current_engine;

int LYWebSearchAdd(const char *definition)
{
    const char *separator = strchr(definition, '|');
    const char *name_end, *url, *url_end, *post, *end, *pattern, *token;
    const char *p, *authority, *path, *fragment;
    size_t name_length, url_length, post_length = 0;
    char *entry;
    int i;

    if (!separator || engine_count == LY_WEB_SEARCH_MAX)
        return 0;
    while (definition < separator && isspace((unsigned char)*definition))
        ++definition;
    name_end = separator;
    while (name_end > definition && isspace((unsigned char)name_end[-1]))
        --name_end;
    name_length = name_end - definition;
    if (!name_length || name_length >= LY_WEB_SEARCH_NAME_SIZE)
        return 0;
    for (p = definition; p < name_end; ++p)
        if ((unsigned char)*p < 32 || (unsigned char)*p == 127)
            return 0;
    for (i = 0; i < engine_count; ++i)
        if (strlen(engines[i].name) == name_length &&
            !strncasecmp(engines[i].name, definition, name_length))
            return 0;

    url = separator + 1;
    while (isspace((unsigned char)*url))
        ++url;
    end = url + strlen(url);
    while (end > url && isspace((unsigned char)end[-1]))
        --end;
    post = strchr(url, '|');
    url_end = post ? post : end;
    while (url_end > url && isspace((unsigned char)url_end[-1]))
        --url_end;
    url_length = url_end - url;
    if (end - url > TEMPLATE_MAX)
        return 0;
    if (!strncmp(url, "https://", 8))
        authority = url + 8;
    else if (!strncmp(url, "http://", 7))
        authority = url + 7;
    else
        return 0;

    path = authority + strcspn(authority, "/?#|");
    if (path == authority || path > url_end)
        return 0;
    pattern = url;
    if (post) {
        token = strstr(url, QUERY_TOKEN);
        if (token && token < url_end)
            return 0;
        do {
            ++post;
        } while (post < end && isspace((unsigned char)*post));
        if (post >= end || strchr(post, '|') || !memchr(post, '=', end - post))
            return 0;
        pattern = post;
        post_length = end - post;
        for (p = post; p < end; ++p)
            if ((unsigned char)*p <= 32 || (unsigned char)*p >= 127)
                return 0;
    }

    token = strstr(pattern, QUERY_TOKEN);
    if (!token || strstr(token + sizeof(QUERY_TOKEN) - 1, QUERY_TOKEN))
        return 0;
    if (!post) {
        fragment = strchr(url, '#');
        if (token <= path || (fragment && token >= fragment))
            return 0;
    }
    for (p = url; p < url_end; ++p)
        if ((unsigned char)*p <= 32 || (unsigned char)*p >= 127)
            return 0;

    entry = malloc(name_length + url_length + post_length + 3);
    if (!entry)
        return 0;
    memcpy(entry, definition, name_length);
    entry[name_length] = '\0';
    memcpy(entry + name_length + 1, url, url_length);
    entry[name_length + url_length + 1] = '\0';
    engines[engine_count].name = entry;
    engines[engine_count].url = entry + name_length + 1;
    if (post) {
        char *stored_post = entry + name_length + url_length + 2;
        memcpy(stored_post, post, post_length);
        stored_post[post_length] = '\0';
        engines[engine_count].post_template = stored_post;
    }
    ++engine_count;
    return 1;
}

int LYWebSearchCount(void)
{
    return engine_count;
}

int LYWebSearchCurrent(void)
{
    return current_engine;
}

const char *LYWebSearchName(int index)
{
    return index >= 0 && index < engine_count ? engines[index].name : NULL;
}

void LYWebSearchSelect(int index)
{
    if (index >= 0 && index < engine_count)
        current_engine = index;
}

void LYWebSearchSelectName(const char *name)
{
    int i;

    for (i = 0; i < engine_count; ++i) {
        if (!strcasecmp(name, engines[i].name)) {
            current_engine = i;
            return;
        }
    }
}

static char *escape_byte(char *out, unsigned char c)
{
    static const char hex[] = "0123456789ABCDEF";

    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_' || c == '~') {
        *out++ = c;
    } else {
        *out++ = '%';
        *out++ = hex[c >> 4];
        *out++ = hex[c & 15];
    }
    return out;
}

int LYWebSearchRequest(const char *query, char **url, char **post_data)
{
    const struct SearchEngine *engine = &engines[current_engine];
    const char *pattern, *token, *tail;
    size_t prefix, suffix, length;
    char *result, *out, *address;

    if (!engine_count || !query)
        return 0;
    while (isspace((unsigned char)*query))
        ++query;
    tail = query + strlen(query);
    while (tail > query && isspace((unsigned char)tail[-1]))
        --tail;
    length = tail - query;
    if (!length || length >= LY_WEB_SEARCH_QUERY_SIZE)
        return 0;

    pattern = engine->post_template ? engine->post_template : engine->url;
    token = strstr(pattern, QUERY_TOKEN);
    prefix = token - pattern;
    token += sizeof(QUERY_TOKEN) - 1;
    suffix = strlen(token);
    result = malloc(prefix + 6 * length + suffix + 1);
    if (!result)
        return 0;
    memcpy(result, pattern, prefix);
    out = result + prefix;
    while (query < tail) {
        unsigned char c = (unsigned char)*query++;
        /* Amiga keyboard text uses Latin-1. Encode it as UTF-8. */
        if (c >= 128) {
            out = escape_byte(out, 0xc0 | (c >> 6));
            c = 0x80 | (c & 63);
        }
        out = escape_byte(out, c);
    }
    memcpy(out, token, suffix + 1);
    if (engine->post_template) {
        address = strdup(engine->url);
        if (!address) {
            free(result);
            return 0;
        }
        *url = address;
        *post_data = result;
    } else {
        *url = result;
        *post_data = NULL;
    }
    return 1;
}
