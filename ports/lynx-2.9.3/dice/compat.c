/* Missing DICE-nx 3.20.0 runtime functions for the offline profile. */
#include <stdlib.h>
#include <time.h>
#include <locale.h>
#include <string.h>
#ifdef __GNUC__
#include <strings.h>
#else

void *memchr(const void *src, int c, size_t n)
{
    const unsigned char *p = src;
    while (n--) {
        if (*p == (unsigned char)c) return (void *)p;
        ++p;
    }
    return NULL;
}
char *setlocale(int category, const char *name)
{
    (void)category;
    if (name && *name && strcmp(name, "C") && strcmp(name, "POSIX")) return NULL;
    return "C";
}
struct tm *gmtime(const time_t *t)
{
    /* DICE localtime() uses its fixed epoch offset without a timezone. */
    return localtime(t);
}
#endif

/* DICE setenv() can write to global ENV:. Keep putenv changes private
 * to this invocation, including during an AmigaDOS RunCommand. */
struct local_var {
    struct local_var *next;
    char *value;
    char name[1];
};
static struct local_var *vars;

static struct local_var *lookup(const char *key, size_t n)
{
    struct local_var *v;
    for (v = vars; v; v = v->next)
        if (strlen(v->name) == n && !strnicmp(v->name, key, n)) return v;
    return NULL;
}

char *local_getenv(const char *key)
{
    struct local_var *v = lookup(key, strlen(key));
    return v ? v->value : getenv(key);
}

int local_putenv(const char *entry)
{
    const char *eq = strchr(entry, '=');
    size_t n = eq ? eq - entry : strlen(entry);
    struct local_var *v = lookup(entry, n);
    char *copy = NULL;
    if (!n) return -1;
    if (eq) {
        copy = malloc(strlen(eq + 1) + 1);
        if (!copy) return -1;
        strcpy(copy, eq + 1);
    }
    if (!v) {
        v = malloc(sizeof(*v) + n);
        if (!v) {
            if (copy) free(copy);
            return -1;
        }
        memcpy(v->name, entry, n);
        v->name[n] = 0;
        v->next = vars;
        vars = v;
    } else if (v->value) {
        free(v->value);
    }
    v->value = copy;
    return 0;
}
