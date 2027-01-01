#include <stdio.h>
#include <string.h>
#include "amiga_test.h"

/* Stand-ins for the two small Lynx services used by the reader. */
typedef struct { char data[80]; int size; } HTChunk;
static void HTChunkPutc(HTChunk *chunk, char byte)
{
    TEST_ASSERT_TRUE(chunk->size < (int)sizeof(chunk->data));
    chunk->data[chunk->size++] = byte;
}
#define HTChunkTerminate(chunk) HTChunkPutc(chunk, 0)

static int lower_ascii(unsigned char c)
{
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

static int strncasecomp(const char *a, const char *b, size_t count)
{
    while (count--) {
        int diff = lower_ascii(*a) - lower_ascii(*b);
        if (diff || !*a) return diff;
        ++a;
        ++b;
    }
    return 0;
}

FAKE_VALUE_FUNC(int, get_byte, FILE *)
FAKE_VALUE_FUNC(long, tell_file, FILE *)
FAKE_VALUE_FUNC(int, seek_file, FILE *, long, int)

#undef fgetc
#undef ftell
#undef fseek
#define fgetc get_byte
#define ftell tell_file
#define fseek seek_file
#include "guide_reader.inc"
#undef fgetc
#undef ftell
#undef fseek

static struct GuideInput input;
static HTChunk line;
static long file_token;

static void memory(const char *s)
{
    input.bytes = s;
    input.size = (long)strlen(s);
    input.pos = 0;
}

TEST_GROUP(Guide);
TEST_SETUP(Guide)
{
    RESET_FAKE(get_byte);
    RESET_FAKE(tell_file);
    RESET_FAKE(seek_file);
    FFF_RESET_HISTORY();
    memset(&input, 0, sizeof(input));
    memset(&line, 0, sizeof(line));
}

TEST_TEAR_DOWN(Guide) {}

TEST(Guide, UnsignedByteAndRepeatedEOF)
{
    memory("A\377");
    TEST_ASSERT_EQUAL_INT('A', guide_get(&input));
    TEST_ASSERT_EQUAL_INT(255, guide_get(&input));
    TEST_ASSERT_EQUAL_INT(EOF, guide_get(&input));
    TEST_ASSERT_EQUAL_INT(EOF, guide_get(&input));
    TEST_ASSERT_EQUAL_INT(2, guide_tell(&input));
    TEST_ASSERT_EQUAL_UINT(0, get_byte_fake.call_count);
}

TEST(Guide, InvalidSeeksPreservePosition)
{
    memory("abc");
    TEST_ASSERT_EQUAL_INT(0, guide_seek(&input, 2));
    TEST_ASSERT_EQUAL_INT(-1, guide_seek(&input, -1));
    TEST_ASSERT_EQUAL_INT(-1, guide_seek(&input, 4));
    TEST_ASSERT_EQUAL_INT('c', guide_get(&input));
    TEST_ASSERT_EQUAL_INT(0, guide_seek(&input, 3));
    TEST_ASSERT_EQUAL_INT(EOF, guide_get(&input));
}

TEST(Guide, MixedLineEndings)
{
    memory("one\rtwo\r\nthree\nfour");
    TEST_ASSERT_TRUE(read_line(&input, &line));
    TEST_ASSERT_EQUAL_STRING("one\n", line.data);
    TEST_ASSERT_EQUAL_INT(4, guide_tell(&input));
    TEST_ASSERT_TRUE(read_line(&input, &line));
    TEST_ASSERT_EQUAL_STRING("two\n", line.data);
    TEST_ASSERT_TRUE(read_line(&input, &line));
    TEST_ASSERT_EQUAL_STRING("three\n", line.data);
    TEST_ASSERT_TRUE(read_line(&input, &line));
    TEST_ASSERT_EQUAL_STRING("four", line.data);
    TEST_ASSERT_FALSE(read_line(&input, &line));
    TEST_ASSERT_EQUAL_UINT(0, seek_file_fake.call_count);
}

TEST(Guide, FileCRRewindsLookahead)
{
    int bytes[] = {'A', '\r', 'B'};
    input.fp = (FILE *)&file_token; /* opaque identity, never dereferenced */
    SET_RETURN_SEQ(get_byte, bytes, 3);
    TEST_ASSERT_TRUE(read_line(&input, &line));
    TEST_ASSERT_EQUAL_STRING("A\n", line.data);
    TEST_ASSERT_EQUAL_UINT(1, seek_file_fake.call_count);
    TEST_ASSERT_EQUAL_PTR(input.fp, seek_file_fake.arg0_val);
    TEST_ASSERT_EQUAL_INT(2, seek_file_fake.arg1_val);
    TEST_ASSERT_EQUAL_INT(SEEK_SET, seek_file_fake.arg2_val);
    TEST_ASSERT_EQUAL_INT(2, guide_tell(&input));
    TEST_ASSERT_EQUAL_UINT(0, tell_file_fake.call_count);
}

TEST(Guide, HeaderRewindsInput)
{
    memory("\n\r\n@DaTaBase Test.guide\n");
    input.pos = 4;
    TEST_ASSERT_TRUE(has_guide_header(&input));
    TEST_ASSERT_EQUAL_INT(0, guide_tell(&input));
    memory("Text\n@database Test.guide\n");
    TEST_ASSERT_FALSE(has_guide_header(&input));
    TEST_ASSERT_EQUAL_INT(0, guide_tell(&input));
    memory("@databaseX");
    TEST_ASSERT_FALSE(has_guide_header(&input));
}

TEST(Guide, HeaderAbortsOnSeekError)
{
    input.fp = (FILE *)&file_token;
    seek_file_fake.return_val = -1;
    TEST_ASSERT_FALSE(has_guide_header(&input));
    TEST_ASSERT_EQUAL_UINT(0, get_byte_fake.call_count);
}

TEST(Guide, SuffixAtQueryBoundary)
{
    TEST_ASSERT_TRUE(guide_suffix("a.GuIdE?node=MAIN", 7));
    TEST_ASSERT_FALSE(guide_suffix("x.guide.bak", 11));
    TEST_ASSERT_FALSE(guide_suffix("guide", 5));
}

TEST(Guide, FileCursorTracksOnlySuccessfulIO)
{
    int bytes[] = {255, EOF, EOF};
    input.fp = (FILE *)&file_token;
    SET_RETURN_SEQ(get_byte, bytes, 3);
    TEST_ASSERT_EQUAL_INT(0, guide_seek(&input, 4095));
    TEST_ASSERT_EQUAL_INT(255, guide_get(&input));
    TEST_ASSERT_EQUAL_INT(EOF, guide_get(&input));
    TEST_ASSERT_EQUAL_INT(EOF, guide_get(&input));
    TEST_ASSERT_EQUAL_INT(4096, guide_tell(&input));
    seek_file_fake.return_val = -1;
    TEST_ASSERT_EQUAL_INT(-1, guide_seek(&input, 7));
    TEST_ASSERT_EQUAL_INT(-1, guide_seek(&input, -1));
    TEST_ASSERT_EQUAL_INT(4096, guide_tell(&input));
    TEST_ASSERT_EQUAL_UINT(2, seek_file_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0, tell_file_fake.call_count);
}

TEST(Guide, HeaderRequiresSuccessfulRewind)
{
    int bytes[] = {'@','d','a','t','a','b','a','s','e',' ',EOF};
    int seeks[] = {0, -1};
    input.fp = (FILE *)&file_token;
    SET_RETURN_SEQ(get_byte, bytes, 11);
    SET_RETURN_SEQ(seek_file, seeks, 2);
    TEST_ASSERT_FALSE(has_guide_header(&input));
    TEST_ASSERT_EQUAL_INT(10, guide_tell(&input));
}
