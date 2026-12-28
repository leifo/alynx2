#include "native_clipboard.h"
#include <libraries/iffparse.h>
#include <proto/iffparse.h>

#define ID_FTXT MAKE_ID('F', 'T', 'X', 'T')
#define ID_CHRS MAKE_ID('C', 'H', 'R', 'S')

struct Library *IFFParseBase;

static struct IFFHandle *open_clipboard(LONG mode)
{
    struct IFFHandle *iff;
    struct ClipboardHandle *unit;

    IFFParseBase = OpenLibrary("iffparse.library", 39);
    if (!IFFParseBase)
        return NULL;

    iff = AllocIFF();
    if (iff) {
        unit = OpenClipboard(0);
        if (unit) {
            iff->iff_Stream = (ULONG)unit;
            InitIFFasClip(iff);
            if (OpenIFF(iff, mode) == 0)
                return iff;
            CloseClipboard(unit);
        }
        FreeIFF(iff);
    }
    CloseLibrary(IFFParseBase);
    IFFParseBase = NULL;
    return NULL;
}

static void close_clipboard(struct IFFHandle *iff)
{
    CloseIFF(iff);
    CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
    FreeIFF(iff);
    CloseLibrary(IFFParseBase);
    IFFParseBase = NULL;
}

int NativeCopyText(const char *text)
{
    struct IFFHandle *iff;
    LONG length = strlen(text);
    int ok;

    if (!length || !(iff = open_clipboard(IFFF_WRITE)))
        return 0;

    ok = PushChunk(iff, ID_FTXT, ID_FORM, IFFSIZE_UNKNOWN) == 0 &&
         PushChunk(iff, 0, ID_CHRS, length) == 0 &&
         WriteChunkBytes(iff, text, length) == length &&
         PopChunk(iff) == 0 && PopChunk(iff) == 0;
    close_clipboard(iff);
    return ok;
}

/* Return the first nonblank line of FTXT without truncating it. */
int NativePasteLine(char *text, size_t capacity)
{
    struct IFFHandle *iff;
    size_t length = 0;
    LONG parsed;
    int ok = 0;

    if (!capacity || !(iff = open_clipboard(IFFF_READ)))
        return 0;
    if (StopChunk(iff, ID_FTXT, ID_CHRS) != 0)
        goto done;

    while ((parsed = ParseIFF(iff, IFFPARSE_SCAN)) == 0) {
        unsigned char bytes[128];
        LONG count, i;

        while ((count = ReadChunkBytes(iff, bytes, sizeof(bytes))) > 0) {
            for (i = 0; i < count; ++i) {
                unsigned char ch = bytes[i];

                if (ch == '\r' || ch == '\n' || ch == '\0') {
                    if (length)
                        goto line_complete;
                    if (ch == '\0')
                        goto done;
                    continue;
                }
                if (!length && (ch == ' ' || ch == '\t'))
                    continue;
                if ((ch < ' ' && ch != '\t') || ch == 127 || length == capacity - 1)
                    goto done;
                text[length++] = ch;
            }
        }
        if (count < 0)
            goto done;
    }
    if (parsed != IFFERR_EOF)
        goto done;

line_complete:
    while (length && (text[length - 1] == ' ' || text[length - 1] == '\t'))
        --length;
    text[length] = '\0';
    ok = length != 0;

done:
    close_clipboard(iff);
    return ok;
}
