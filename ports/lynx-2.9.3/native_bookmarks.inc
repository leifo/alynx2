/* Included by LYBookmark.c. Keep the bookmark fallback separate from
 * Home_Dir(), which Lynx also uses for preferences and temporary files. */
#include <native_lynx.h>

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
    return 1;
}

#ifdef ALYNX_PPC_BOOKMARKS
#include <bookmark_edit.h>
#endif
