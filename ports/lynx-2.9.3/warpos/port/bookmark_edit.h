/* The WarpOS runtime has DOS file streams, but no Unix scratch-file
 * descriptors or chmod. Keep both names on the destination volume.
 * AmigaDOS Rename refuses to overwrite an existing destination. */
extern unsigned LocalTaskId(void);

struct BookmarkEdit {
    char staging[LY_MAXPATH];
    char backup[LY_MAXPATH];
    int replace;
};

static FILE *bookmark_begin(struct BookmarkEdit *edit, const char *path, int replace)
{
    struct stat info;
    const char *leaf = strrchr(path, '/');
    size_t prefix;

    if (!leaf)
        leaf = strrchr(path, ':');
    prefix = leaf ? (size_t)(leaf + 1 - path) : 0;
    if (prefix + 20 > sizeof(edit->staging))
        return NULL;
    memcpy(edit->staging, path, prefix);
    sprintf(edit->staging + prefix, "aly-%08x.tmp", LocalTaskId());
    strcpy(edit->backup, edit->staging);
    strcpy(strrchr(edit->backup, '.'), ".bak");
    edit->replace = replace;
    if (!stricmp(path, edit->staging) || !stricmp(path, edit->backup) ||
        stat(edit->staging, &info) == 0 || stat(edit->backup, &info) == 0)
        return NULL;
    return fopen(edit->staging, "wb");
}

/* Copy only the original bytes preceding the closing markup. Lynx
 * already holds the suffix and will write it after the new entry. */
static FILE *bookmark_prefix(struct BookmarkEdit *edit, const char *path,
                             FILE *input, int length)
{
    char block[4096];
    FILE *output = NULL;
    if (fseek(input, 0, SEEK_SET) == 0)
        output = bookmark_begin(edit, path, 1);
    while (output && length > 0) {
        size_t n = (size_t) length < sizeof(block) ? (size_t) length : sizeof(block);
        if (fread(block, 1, n, input) != n || fwrite(block, 1, n, output) != n) {
            fclose(output);
            remove(edit->staging);
            output = NULL;
            break;
        }
        length -= (int)n;
    }
    fclose(input);
    return output;
}

static int bookmark_commit(struct BookmarkEdit *edit, FILE *fp, const char *path)
{
    int ok = !ferror(fp) && fflush(fp) == 0;
    if (fclose(fp) != 0)
        ok = 0;
    if (ok && (!edit->replace || rename(path, edit->backup) == 0)) {
        if (rename(edit->staging, path) == 0) {
            if (edit->replace)
                remove(edit->backup);
            return 1;
        }
        if (edit->replace && rename(edit->backup, path) != 0)
            HTUserMsg2("Original bookmarks kept in %s", edit->backup);
    }
    remove(edit->staging);
    return 0;
}
