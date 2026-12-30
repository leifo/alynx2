/* Included by the staged HTAmigaGuide.c. HTLoadFile has already checked
 * local access. Keep the original URL as the base for all relative links. */
static int packed_html(const char *data, long length)
{
    while (length && isspace((unsigned char)*data)) {
        ++data;
        --length;
    }
    return (length >= 5 && (!strncasecomp(data, "<html", 5) ||
                           !strncasecomp(data, "<head", 5) ||
                           !strncasecomp(data, "<body", 5))) ||
           (length >= 14 && !strncasecomp(data, "<!doctype html", 14));
}

int HTTryPackedDocument(const char *address, const char *path, HTFormat type,
                        HTParentAnchor *anchor, HTFormat format, HTStream *sink,
                        int *status)
{
    const char *query = strchr(address, '?');
    const char *error;
    char *base = NULL, *filename = NULL, *wanted = NULL, *data;
    long length;

    if (format != WWW_PRESENT || (query && strncmp(query, "?node=", 6)))
        return 0;
    if (query) {
        StrAllocCopy(base, address);
        base[query - address] = 0;
        filename = HTLocalName(base);
        FREE(base);
        if (!filename)
            return 0;
        path = filename;
    }
    length = NativeXFDRead(path, query != NULL, &data, &error);
    if (length < 0) {
        HTAlert(error);
        *status = HT_NOT_LOADED;
    } else if (length > 0) {
        struct GuideInput input = {NULL, data, length, 0};
        if (has_guide_header(&input)) {
            if (query) {
                StrAllocCopy(wanted, query + 6);
                HTUnEscape(wanted);
            }
            *status = render_guide(&input, path, wanted, anchor, format, sink);
            FREE(wanted);
        } else {
            HTChunk chunk = {0};
            chunk.data = data;
            chunk.size = length;
            if (type != HTAtom_for("text/markdown"))
                type = (type == WWW_HTML || packed_html(data, length))
                    ? WWW_HTML : WWW_PLAINTEXT;
            *status = HTParseMem(type, format, anchor, &chunk, sink);
            NativeXFDFree();
        }
    }
    FREE(filename);
    return length != 0;
}
