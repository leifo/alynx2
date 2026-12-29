#ifndef ALYNX_NATIVE_XFD_H
#define ALYNX_NATIVE_XFD_H

/* Positive byte count, zero for an ordinary file, negative on refusal.
 * A successful read borrows the buffer until NativeXFDFree or the next
 * cache miss. Only Guide node links may reuse a previous buffer. */
long NativeXFDRead(const char *path, int node, char **data, const char **error);
void NativeXFDFree(void);

#endif
