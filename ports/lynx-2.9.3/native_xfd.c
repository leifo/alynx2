/* Local data files only. Keep Amiga types and XFD's ABI outside Lynx. */
#include "native_xfd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <proto/exec.h>
#include <proto/xfdmaster.h>

#define INPUT_LIMIT (1024UL * 1024)
#define OUTPUT_LIMIT (2UL * 1024 * 1024)
#define FORBIDDEN (XFDPFF_ADDR | XFDPFF_RELOC | XFDPFF_PASSWORD | XFDPFF_KEY16 | XFDPFF_KEY32)

struct xfdMasterBase *xfdMasterBase;
static int initialized;
static struct {
    char *path;
    time_t modified;
    long size;
    void *allocation;
    ULONG capacity;
    char *bytes;
    ULONG length;
} cache;

void NativeXFDFree(void)
{
    if (cache.allocation)
        FreeMem(cache.allocation, cache.capacity);
    free(cache.path);
    memset(&cache, 0, sizeof(cache));
}

static void shutdown_xfd(void)
{
    NativeXFDFree();
    if (xfdMasterBase)
        CloseLibrary((struct Library *)xfdMasterBase);
    xfdMasterBase = NULL;
}

static int available(void)
{
    if (!initialized) {
        initialized = 1;
        xfdMasterBase = (struct xfdMasterBase *)OpenLibrary(XFDM_NAME, XFDM_VERSION);
        if (xfdMasterBase && atexit(shutdown_xfd))
            shutdown_xfd();
    }
    return xfdMasterBase != NULL;
}

long NativeXFDRead(const char *path, int node, char **data, const char **error)
{
    struct stat st;
    struct xfdBufferInfo *info;
    unsigned char *source;
    FILE *fp;
    ULONG n, need, len;
    UWORD flags;
    long result = 0;

    *data = NULL;
    *error = NULL;
    if (!available() || stat(path, &st) || !S_ISREG(st.st_mode))
        return 0;
    if (node && cache.path && !strcmp(cache.path, path) &&
        st.st_size == cache.size && st.st_mtime == cache.modified) {
        *data = cache.bytes;
        return cache.length;
    }
    NativeXFDFree();
    /* Leave large ordinary files on Lynx's streaming path. */
    if (st.st_size < 8 || st.st_size > INPUT_LIMIT)
        return 0;
    n = st.st_size;
    fp = fopen(path, "rb");
    if (!fp)
        return 0;
    source = malloc(n);
    if (!source || fread(source, 1, n, fp) != n) {
        fclose(fp);
        free(source);
        return 0;
    }
    fclose(fp);
    info = xfdAllocObject(XFDOBJ_BUFFERINFO);
    if (!info) {
        free(source);
        return 0;
    }
    info->xfdbi_SourceBuffer = source;
    info->xfdbi_SourceBufLen = n;
    info->xfdbi_Flags = XFDFF_RECOGEXTERN;
    if (!xfdRecogBuffer(info))
        goto done;

    result = -1;
    flags = info->xfdbi_PackerFlags;
    need = info->xfdbi_MinTargetLen;
    if (!(flags & XFDPFF_DATA) || (flags & FORBIDDEN)) {
        *error = "XFD: only unprotected data files can be displayed.";
        goto done;
    }
    if (!(flags & XFDPFF_RECOGLEN) || !need || need > OUTPUT_LIMIT ||
        info->xfdbi_FinalTargetLen > OUTPUT_LIMIT) {
        *error = "XFD: unknown unpacked size or over the 2 MiB limit.";
        goto done;
    }

    /* Prefer a preallocated target. Some older data slaves only report
     * their requirements and must allocate the output themselves. */
    if (flags & XFDPFF_USERTARGET) {
        cache.capacity = need;
        cache.allocation = AllocMem(need, MEMF_ANY);
        if (!cache.allocation) {
            *error = "XFD: insufficient memory.";
            goto done;
        }
        info->xfdbi_Flags |= XFDFF_USERTARGET;
        info->xfdbi_UserTargetBuf = cache.allocation;
        info->xfdbi_UserTargetBufLen = need;
    }
    info->xfdbi_TargetBufMemType = MEMF_ANY;
    if (!xfdDecrunchBuffer(info)) {
        *error = "XFD: decrunch failed.";
        goto done;
    }
    if (!(flags & XFDPFF_USERTARGET)) {
        cache.allocation = info->xfdbi_TargetBuffer;
        cache.capacity = info->xfdbi_TargetBufLen;
    }
    cache.bytes = info->xfdbi_TargetBuffer;
    len = info->xfdbi_TargetBufSaveLen;
    if (!cache.allocation || !cache.bytes || !len || len > cache.capacity ||
        cache.capacity > OUTPUT_LIMIT ||
        (ULONG)cache.bytes - (ULONG)cache.allocation > cache.capacity - len) {
        *error = "XFD: invalid output size.";
        goto done;
    }
    /* Reject binary output even if the packer classified it as data. */
    if (memchr(cache.bytes, 0, len)) {
        *error = "XFD: unpacked file is not a text document.";
        goto done;
    }
    cache.path = strdup(path);
    cache.size = n;
    cache.modified = st.st_mtime;
    cache.length = len;
    *data = cache.bytes;
    result = len;
done:
    xfdFreeObject(info);
    free(source);
    if (result < 0)
        NativeXFDFree();
    return result;
}
