"""Install the PPC string formatter in an expanded WarpOS tree."""
from pathlib import Path
import sys

source = Path(sys.argv[1]) / 'www/HTString.c'
text = source.read_text(encoding='latin-1')
include = '#include <LYStrings.h>'
assert text.count(include) == 1
text = text.replace(include, include + '''

#if defined(AMIGA) && defined(__PPC__)
#include <limits.h>
#include <exec/memory.h>
#include <proto/exec.h>
#endif''')
old = '''    if (ptr != NULL)
	ptr = (char *) realloc(ptr, length);
    else
	ptr = (char *) malloc(length);
    if (ptr == NULL)
	outofmem(__FILE__, "HTAlloc");'''
assert text.count(old) == 1
text = text.replace(old, '''#if defined(AMIGA) && defined(__PPC__)
    const char *operation = ptr ? "realloc" : "malloc";
#endif

    if (ptr != NULL)
	ptr = (char *) realloc(ptr, length);
    else
	ptr = (char *) malloc(length);
    if (ptr == NULL) {
#if defined(AMIGA) && defined(__PPC__)
	unsigned long free_fast = AvailMem(MEMF_FAST);
	unsigned long largest_fast = AvailMem(MEMF_FAST | MEMF_LARGEST);

	fprintf(stderr, "ALynx PPC HTAlloc: %s(%lu), Fast RAM %lu, largest block %lu bytes\\n",
		operation, (unsigned long) length, free_fast, largest_fast);
\tfflush(stderr);
#endif
	outofmem(__FILE__, "HTAlloc");
    }''')
needle = '''#ifdef HAVE_VASPRINTF
    /*
     * Use vasprintf()'''
assert text.count(needle) == 1
text = text.replace(needle, '''#if defined(AMIGA) && defined(__PPC__)
    char small[256];
    char *buffer = small;
    char *result;
    int count;
    size_t size;

    if (isEmpty(fmt))
	return NULL;

    /*
     * The WarpOS va_list holds a pointer into the argument save area.
     * Each call to vsnprintf gets its own copy of that cursor. Keep the
     * formatted text separate until all arguments have been consumed:
     * a string argument can point into *pstr.
     */
    count = vsnprintf(small, sizeof(small), fmt, *ap);
    if (count < 0 || count == INT_MAX)
	return NULL;
    size = (size_t) count + 1;
    if (size > sizeof(small)) {
	buffer = HTAlloc(NULL, size);
	if (vsnprintf(buffer, size, fmt, *ap) != count) {
	    free(buffer);
	    return NULL;
	}
    }
    if (dst_len > (size_t) -1 - size)
	outofmem(__FILE__, "StrAllocVsprintf");
    if (buffer != small && (!pstr || !*pstr)) {
	result = buffer;
    } else {
	result = HTAlloc(pstr ? *pstr : NULL, dst_len + size);
	memcpy(result + dst_len, buffer, size);
	if (buffer != small)
	    free(buffer);
    }
    if (pstr)
	*pstr = result;
    return result;
#elif defined(HAVE_VASPRINTF)
    /*
     * Use vasprintf()''')
source.write_text(text, encoding='latin-1')
