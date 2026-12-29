/* AmigaDOS drawers, with no external copy command or shell interpolation. */
#include <native_ui.h>
#include <LYCharUtils.h>
#include <native_lynx.h>

#define MAX_DRAWERS 12
static char drawers[MAX_DRAWERS][256];
static int drawer_count;
int native_saved;

int NativeAddDrawer(char *name)
{
    size_t len = strlen(name);
    if (drawer_count < MAX_DRAWERS && len && len < sizeof(drawers[0]) &&
        strchr(name, ':') && !strpbrk(name, "<>\"\r\n"))
        strcpy(drawers[drawer_count++], name);
    return 0;
}

static void native_options(FILE *fp, const char *file, const char *suggestion)
{
    int i;
    char *escaped = HTEscape(suggestion, URL_XALPHAS);
    fprintf(fp, "   <a href=\"%s//Method=-1/File=%s/SugFile=%s\">Save anywhere on disk...</a>\n",
            STR_LYNXDOWNLOAD, file, escaped);
    for (i = 0; i < drawer_count; ++i) {
        char *label = NULL;
        StrAllocCopy(label, drawers[i]);
        LYEntify(&label, TRUE);
        fprintf(fp, "   <a href=\"%s//Method=-%d/File=%s/SugFile=%s\">Save to %s</a>\n",
                STR_LYNXDOWNLOAD, i + 2, file, escaped, label);
        FREE(label);
    }
    FREE(escaped);
}

/* Resolve the chosen drawer before creating anything. An absent assign
 * or a cancelled requester must never become a write to the current dir. */
static void native_save(const char *file, int method, const char *suggestion)
{
    char chosen[1024], path[LY_MAXPATH], *leaf, *slash;
    unsigned char data[8192];
    FILE *src, *dst;
    size_t length;
    int ok = 1;

    if (no_disk_save || method > -1 || method < -1 - drawer_count)
        return;
    if (!non_empty(suggestion) || strpbrk(suggestion, ":/\\\r\n") ||
        !strcmp(suggestion, ".") || !strcmp(suggestion, ".."))
        suggestion = "download.bin";
    if (method == -1) {
        int selected = NativeDownloadPath(drawer_count ? drawers[0] : "RAM:",
                                          suggestion, chosen, sizeof(chosen));
        if (selected <= 0) {
            if (selected < 0)
                HTAlert("Could not select the download destination.");
            return;
        }
    } else {
        const char *drawer = drawers[-method - 2];
        char last = drawer[strlen(drawer) - 1];
        if (strlen(drawer) + strlen(suggestion) + 2 > sizeof(chosen)) {
            HTAlert("Download path too long.");
            return;
        }
        sprintf(chosen, "%s%s%s", drawer, last == ':' || last == '/' ? "" : "/", suggestion);
    }
    slash = strrchr(chosen, '/');
    if (!slash)
        slash = strrchr(chosen, ':');
    if (!slash || !slash[1]) {
        HTAlert("Please choose an absolute AmigaDOS path.");
        return;
    }
    leaf = slash + 1;
    length = (size_t)(leaf - chosen);
    {
        char dir[sizeof(chosen)];
        memcpy(dir, chosen, length);
        dir[length] = 0;
        if (!NativePath(dir, path, sizeof(path)) ||
            strlen(path) + strlen(leaf) + 2 > sizeof(path)) {
            HTAlert("Download drawer or assign is not available.");
            return;
        }
    }
    if (path[strlen(path) - 1] != '/')
        strcat(path, "/");
    strcat(path, leaf);
    if (!strcasecomp(file, path) || LYValidateOutput(path) != 'Y')
        return;
    src = fopen(file, "rb");
    dst = src ? fopen(path, "wb") : NULL;
    if (!dst) {
        if (src)
            fclose(src);
        HTAlert(CANNOT_DOWNLOAD_FILE);
        return;
    }
    while ((length = fread(data, 1, sizeof(data), src)) != 0) {
        if (fwrite(data, 1, length, dst) != length) {
            ok = 0;
            break;
        }
    }
    if (ferror(src) || ferror(dst))
        ok = 0;
    fclose(src);
    if (fclose(dst) != 0 || !ok) {
        HTAlert("Download write failed. The saved file may be incomplete.");
        return;
    }
    native_saved = 1;
    HTInfoMsg("File saved.");
}
