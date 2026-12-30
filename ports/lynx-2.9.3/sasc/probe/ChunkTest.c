/* Same input, operations and verification for both Amiga compilers. */
#include <stdio.h>
#include <time.h>
#include "HTChunk.c"

#ifdef ALYNX_BENCH
static int batch(void)
#else
int main(void)
#endif
{
    static const char expected[] = "<a>Amiga \303\244 \342\202\254</a>\n";
    HTChunk *chunk = HTChunkCreate(64);
#if defined(CLOCKS_PER_SEC) && !defined(ALYNX_BENCH)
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
#ifndef ALYNX_BENCH
    puts("PASS HTChunk, 10000 records");
#endif
#if defined(CLOCKS_PER_SEC) && !defined(ALYNX_BENCH)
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

#ifdef ALYNX_BENCH
/* Time complete, verified batches. No console I/O in the measured loop. */
int main(void)
{
    clock_t start, end;
    unsigned long count = 0, elapsed = 0;
    unsigned long hz = (unsigned long)CLOCKS_PER_SEC;

    if (batch() != 0)
        return 20;
    start = clock();
    if (start == (clock_t)-1 || hz == 0)
        goto bad_clock;
    do {
        if (batch() != 0)
            return 20;
        ++count;
        end = clock();
        if (end == (clock_t)-1 || end < start)
            goto bad_clock;
        elapsed = (unsigned long)(end - start);
        if (count >= 10000 && elapsed < 2 * hz)
            goto bad_clock;
    } while (elapsed < 2 * hz);

    printf("PASS %lu x 10000 records in %lu ticks at %lu ticks/sec\n",
           count, elapsed, hz);
    printf("%lu us per 10000 records\n",
           ((elapsed / hz) * 1000000UL +
            ((elapsed % hz) * (1000000UL / hz))) / count);
    return 0;
bad_clock:
    puts("No usable clock reading");
    return 20;
}
#endif
