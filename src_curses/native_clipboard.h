#ifndef ALYNX_NATIVE_CLIPBOARD_H
#define ALYNX_NATIVE_CLIPBOARD_H

#include <stddef.h>

int NativeCopyText(const char *text);
int NativePasteLine(char *text, size_t capacity);

#endif
