/* Same input, operations and verification for both Amiga compilers. */
#include <stdio.h>
#include <time.h>
#include "HTChunk.c"

int main(void)
{
    static const char expected[] = "<a>Amiga \303\244 \342\202\254</a>\n";
    HTChunk *chunk = HTChunkCreate(64);
#ifdef CLOCKS_PER_SEC
    clock_t start = clock();
#endif
    int pass, i;

    for (pass = 0; pass < 100; ++pass) {
        HTChunkClear(chunk);
        for (i = 0; i < 100; ++i) {
            HTChunkPuts(chunk, "<a>Amiga ");
            HTChunkPutUtf8Char(chunk, 0xe4);
            HTChunkPutc(chunk, ' ');
            HTChunkPutUtf8Char(chunk, 0x20ac);
            HTChunkPutb(chunk, "</a>\n", 5);
        }
        HTChunkTerminate(chunk);
        if (chunk->size != 100 * (sizeof(expected) - 1) + 1 ||
            chunk->data[chunk->size - 1] != '\0')
            goto failed;
        for (i = 0; i < 100; ++i)
            if (memcmp(chunk->data + i * (sizeof(expected) - 1),
                       expected, sizeof(expected) - 1))
                goto failed;
    }
    HTChunkFree(chunk);
    puts("PASS HTChunk, 10000 records");
#ifdef CLOCKS_PER_SEC
    if (start != (clock_t)-1) {
        clock_t end = clock();
        if (end != (clock_t)-1 && end >= start)
            printf("%lu ticks at %lu ticks/sec\n",
                   (unsigned long)(end - start), (unsigned long)CLOCKS_PER_SEC);
    }
#endif
    return 0;
failed:
    HTChunkFree(chunk);
    puts("FAIL HTChunk");
    return 20;
}
