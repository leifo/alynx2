/* Included by LYBookmark.c. Keep the bookmark fallback separate from
 * Home_Dir(), which Lynx also uses for preferences and temporary files. */
#include <native_lynx.h>

#ifdef ALYNX_68K_RELEASE
#include <fcntl.h>
#include <unistd.h>

/* The distribution never contains a file named like the user's list.
 * Seed just the standard file, once, before either -book or the menu
 * reads it. Even an intentionally empty existing list belongs to the user. */
static void seed_bookmarks(const char *path)
{
    static int checked;
    FILE *src;
    int fd, ok = 1;
    char block[512];
    size_t n;

    if (checked || LYValidate || (dump_output_immediately && !bookmark_start))
        return;
    checked = 1;
    if (access(path, F_OK) == 0)
        return;
    src = fopen("/PROGDIR/DefaultBookmarks.html", "rb");
    if (!src)
        return;
    fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd >= 0) {
        while ((n = fread(block, 1, sizeof(block), src)) != 0) {
            if (write(fd, block, n) != (ssize_t)n) {
                ok = 0;
                break;
            }
        }
        if (close(fd) != 0 || !ok || ferror(src))
            remove(path);
    }
    fclose(src);
}
#endif

int NativeBookmarkPath(char *out, int size, const char *page)
{
    const char *home = LYGetEnv("HOME");
    char base[LY_MAXPATH];
    size_t len;

    *out = 0;
    if (!page)
        return 0;
    if (!strncmp(page, "./", 2))
        page += 2;
    if (!home || !*home)
        home = "PROGDIR:";
    if (strlen(home) >= sizeof(base) - 1)
        return 0;
    strcpy(base, home);
#ifdef ALYNX_LOCAL
    /* WarpOS and SAS/C use native DOS names. Accept /Volume/drawer too. */
    if (base[0] == '/') {
        char *slash;
        memmove(base, base + 1, strlen(base));
        slash = strchr(base, '/');
        if (slash)
            *slash = ':';
        else
            strcat(base, ":");
    }
#else
    /* The 68k clib2 build uses Unix path translation. */
    if (strchr(base, ':')) {
        memmove(base + 1, base, strlen(base) + 1);
        base[0] = '/';
        *strchr(base, ':') = '/';
    }
#endif
    len = strlen(base);
    if (!len || len + strlen(page) + 2 > (size_t)size)
        return 0;
    strcpy(out, base);
    if (base[len - 1] != ':' && base[len - 1] != '/')
        strcat(out, "/");
    strcat(out, page);
#ifdef ALYNX_68K_RELEASE
    if (!strcmp(page, "lynx_bookmarks.html"))
        seed_bookmarks(out);
#endif
    return 1;
}

#ifdef ALYNX_PPC_BOOKMARKS
#include <bookmark_edit.h>
#endif
