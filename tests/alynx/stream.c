/* Optional local benchmark sources. Only this test compilation redirects DOS. */
#include <stdio.h>
#include <string.h>
#include "amiga_test.h"
#include "bench.h"

typedef unsigned long BPTR;
typedef long LONG;
typedef char *STRPTR;
#define MODE_OLDFILE 1005

FAKE_VALUE_FUNC(BPTR, dosOpen, STRPTR, LONG)
FAKE_VALUE_FUNC(LONG, dosRead, BPTR, void *, LONG)
FAKE_VALUE_FUNC(LONG, dosClose, BPTR)

#define Open dosOpen
#define Read dosRead
#define Close dosClose
#include "stream_reader.inc"
#undef Open
#undef Read
#undef Close

static char buffer[4096];
static LONG length, pos, expected_request;
static int wrong_request;

static LONG read_bytes(BPTR handle, void *dst, LONG want)
{
    LONG n = length - pos;
    if (handle != 77 || want != expected_request) {
        wrong_request = 1;
        return -1;
    }
    if (n > want) n = want;
    memset(dst, 'x', n);
    pos += n;
    return n;
}

static LONG read_short(BPTR handle, void *dst, LONG want)
{
    LONG n = length - pos;
    (void)handle;
    if (n > 3) n = 3;
    if (n > want) n = want;
    memcpy(dst, "Test123" + pos, n);
    pos += n;
    return n;
}

TEST_GROUP(Stream);
TEST_SETUP(Stream)
{
    RESET_FAKE(dosOpen);
    RESET_FAKE(dosRead);
    RESET_FAKE(dosClose);
    FFF_RESET_HISTORY();
    memset(&benchIO, 0, sizeof(benchIO));
    benchBufferKiB = 16;
    dosOpen_fake.return_val = 77;
    dosClose_fake.return_val = 1;
    dosRead_fake.custom_fake = read_bytes;
    expected_request = 16384;
    wrong_request = length = pos = 0;
}
TEST_TEAR_DOWN(Stream)
{
    if (benchReading()) benchFinishRead();
}

static void check_reads(int kib, int expected)
{
    /* Byte lengths of the four uncompressed fixtures. Each file ends
     * with one additional Read that returns zero. */
    static const LONG sizes[] = {211546, 608347, 205025, 149538};
    int j, n;
    LONG out;
    benchBufferKiB = kib;
    expected_request = kib * 1024L;
    for (j = 0; j < 4; ++j) {
        length = sizes[j];
        pos = out = 0;
        TEST_ASSERT_TRUE(benchStartRead("RAM:test"));
        while ((n = benchReadBlock(buffer, sizeof(buffer))) > 0) {
            TEST_ASSERT_TRUE(n <= 4096);
            out += n;
            TEST_ASSERT_TRUE(out <= length);
        }
        TEST_ASSERT_EQUAL_INT(0, n);
        TEST_ASSERT_EQUAL_INT(length, out);
        TEST_ASSERT_TRUE(benchFinishRead());
    }
    TEST_ASSERT_FALSE(wrong_request);
    TEST_ASSERT_EQUAL_UINT(expected, dosRead_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(expected, benchIO.reads);
    TEST_ASSERT_EQUAL_UINT(289, benchIO.blocks);
    TEST_ASSERT_EQUAL_UINT(4, dosClose_fake.call_count);
}

TEST(Stream, Buffer4KiB)  { check_reads(4, 293); }
TEST(Stream, Buffer16KiB) { check_reads(16, 78); }
TEST(Stream, Buffer32KiB) { check_reads(32, 42); }

TEST(Stream, ShortReads)
{
    length = 7;
    dosRead_fake.custom_fake = read_short;
    TEST_ASSERT_TRUE(benchStartRead("RAM:test"));
    TEST_ASSERT_EQUAL_INT(7, benchReadBlock(buffer, sizeof(buffer)));
    TEST_ASSERT_EQUAL_MEMORY("Test123", buffer, 7);
    TEST_ASSERT_EQUAL_INT(0, benchReadBlock(buffer, sizeof(buffer)));
    TEST_ASSERT_EQUAL_UINT(4, dosRead_fake.call_count);
    TEST_ASSERT_EQUAL_INT(16384, dosRead_fake.arg2_history[0]);
    TEST_ASSERT_TRUE(benchFinishRead());
    TEST_ASSERT_EQUAL_UINT(1, dosClose_fake.call_count);
    TEST_ASSERT_TRUE(fff.call_history[0] == (fff_function_t)dosOpen);
    TEST_ASSERT_TRUE(fff.call_history[5] == (fff_function_t)dosClose);
}

TEST(Stream, ReadErrorAfterPartialData)
{
    LONG partial[] = {3, -1};
    dosRead_fake.custom_fake = NULL;
    SET_RETURN_SEQ(dosRead, partial, 2);
    TEST_ASSERT_TRUE(benchStartRead("RAM:test"));
    TEST_ASSERT_EQUAL_INT(-1, benchReadBlock(buffer, sizeof(buffer)));
    TEST_ASSERT_FALSE(benchFinishRead());
    TEST_ASSERT_EQUAL_UINT(2, dosRead_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(1, dosClose_fake.call_count);
    TEST_ASSERT_FALSE(benchReading());
}

TEST(Stream, OpenError)
{
    dosOpen_fake.return_val = 0;
    TEST_ASSERT_FALSE(benchStartRead("RAM:test"));
    TEST_ASSERT_EQUAL_UINT(0, dosRead_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0, dosClose_fake.call_count);
}

TEST(Stream, CloseError)
{
    dosClose_fake.return_val = 0;
    TEST_ASSERT_TRUE(benchStartRead("RAM:test"));
    TEST_ASSERT_EQUAL_INT(0, benchReadBlock(buffer, sizeof(buffer)));
    TEST_ASSERT_FALSE(benchFinishRead());
    TEST_ASSERT_EQUAL_UINT(1, dosClose_fake.call_count);
    TEST_ASSERT_FALSE(benchReading());
}
