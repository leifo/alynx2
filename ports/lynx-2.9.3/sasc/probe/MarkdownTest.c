/* Exercise MD4C with the same flags as HTMarkdown.c, independent of Lynx. */
#include <stdio.h>
#include <string.h>
#include <md4c-html.h>

static const char sample[] =
    "\357\273\277# Amiga\n\n"
    "**bold** and *italic*, Gr\303\274\303\237e &copy;\n\n"
    "[Guide][ref] and https://example.org/\n\n"
    "[ref]: TestGuide \"Chapter\"\n\n"
    "| CPU | Chip |\n| --- | --- |\n| 68000 | OCS |\n\n"
    "7. Seven\n\n"
    "<script>literal</script>\n";
static const char *checks[] = {
    "<h1>Amiga</h1>", "<strong>bold</strong>", "<em>italic</em>",
    "Gr\303\274\303\237e \302\251", "<a href=\"TestGuide\" title=\"Chapter\">Guide</a>",
    "href=\"https://example.org/\"", "<table>", "<td>68000</td>",
    "<ol start=\"7\">", "&lt;script&gt;literal&lt;/script&gt;"
};
static char html[2048];
static size_t used;
static int overflow;

static void output(const MD_CHAR *bytes, MD_SIZE n, void *unused)
{
    (void)unused;
    if (n >= sizeof(html) - used) {
        overflow = 1;
        return;
    }
    memcpy(html + used, bytes, n);
    used += n;
    html[used] = 0;
}

int main(void)
{
    unsigned i;
    int rc = md_html(sample, sizeof(sample) - 1, output, NULL,
                     MD_FLAG_NOHTML | MD_FLAG_TABLES | MD_FLAG_PERMISSIVEURLAUTOLINKS,
                     MD_HTML_FLAG_SKIP_UTF8_BOM);
    if (rc || overflow || strncmp(html, "<h1>", 4) || strstr(html, "<script>")) {
        printf("FAIL Markdown, rc=%d overflow=%d\n%s\n", rc, overflow, html);
        return 10;
    }
    for (i = 0; i < sizeof(checks) / sizeof(checks[0]); ++i) {
        if (!strstr(html, checks[i])) {
            printf("FAIL Markdown check %u, expected %s\n%s\n", i+1, checks[i], html);
            return 10;
        }
    }
    printf("PASS Markdown, %u checks\n", i);
    return 0;
}
