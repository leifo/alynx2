#include "amiga_test.h"
#include "native_io.c"

FAKE_VALUE_FUNC(void *, FindTask, const char *)
FAKE_VALUE_FUNC(BPTR, Lock, const char *, long)
FAKE_VALUE_FUNC(int, NameFromLock, BPTR, char *, long)
FAKE_VOID_FUNC(UnLock, BPTR)
FAKE_VOID_FUNC(Delay, unsigned long)

static struct Process process;
static int window;
static char path[40];

static BPTR lock_no_requester(const char *name, long access)
{
    (void)name;
    (void)access;
    TEST_ASSERT_EQUAL_PTR((APTR)-1, process.pr_WindowPtr);
    return 17;
}

static int resolved(BPTR lock, char *out, long size)
{
    TEST_ASSERT_EQUAL_PTR(&window, process.pr_WindowPtr);
    TEST_ASSERT_EQUAL_UINT(17, lock);
    TEST_ASSERT_EQUAL_INT(sizeof(path)-1, size);
    strcpy(out, "RAM:Docs/example.guide");
    return 1;
}

TEST_GROUP(NativeIO);
TEST_SETUP(NativeIO)
{
    RESET_FAKE(FindTask);
    RESET_FAKE(Lock);
    RESET_FAKE(NameFromLock);
    RESET_FAKE(UnLock);
    RESET_FAKE(Delay);
    FFF_RESET_HISTORY();
    process.pr_WindowPtr = &window;
    FindTask_fake.return_val = &process;
    Lock_fake.custom_fake = lock_no_requester;
    NameFromLock_fake.custom_fake = resolved;
    memset(path, 0, sizeof(path));
}

TEST_TEAR_DOWN(NativeIO)
{
    TEST_ASSERT_EQUAL_PTR(&window, process.pr_WindowPtr);
}

TEST(NativeIO, ResolveAssign)
{
    TEST_ASSERT_TRUE(NativePath("HELP:example.guide", path, sizeof(path)));
    TEST_ASSERT_EQUAL_STRING("/RAM/Docs/example.guide", path);
    TEST_ASSERT_EQUAL_STRING("HELP:example.guide", Lock_fake.arg0_val);
    TEST_ASSERT_EQUAL_INT(ACCESS_READ, Lock_fake.arg1_val);
    TEST_ASSERT_EQUAL_UINT(1, UnLock_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(17, UnLock_fake.arg0_val);
    TEST_ASSERT_EQUAL_UINT(4, fff.call_history_idx);
    TEST_ASSERT_TRUE(fff.call_history[2] == (fff_function_t)NameFromLock);
    TEST_ASSERT_TRUE(fff.call_history[3] == (fff_function_t)UnLock);
}

TEST(NativeIO, MissingAssignRestoresRequester)
{
    Lock_fake.custom_fake = NULL;
    Lock_fake.return_val = 0;
    TEST_ASSERT_FALSE(NativePath("MISSING:file", path, sizeof(path)));
    TEST_ASSERT_EQUAL_UINT(1, Lock_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0, NameFromLock_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0, UnLock_fake.call_count);
}

TEST(NativeIO, NameFailureReleasesLock)
{
    NameFromLock_fake.custom_fake = NULL;
    NameFromLock_fake.return_val = 0;
    TEST_ASSERT_FALSE(NativePath("RAM:bad", path, sizeof(path)));
    TEST_ASSERT_EQUAL_UINT(1, UnLock_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(17, UnLock_fake.arg0_val);
}

TEST(NativeIO, RejectNameWithoutVolume)
{
    NameFromLock_fake.custom_fake = NULL;
    NameFromLock_fake.return_val = 1;
    strcpy(path + 1, "relative");
    TEST_ASSERT_FALSE(NativePath("RAM:bad", path, sizeof(path)));
    TEST_ASSERT_EQUAL_UINT(1, UnLock_fake.call_count);
}

TEST(NativeIO, NonPositiveDelay)
{
    napms(-1);
    napms(0);
    TEST_ASSERT_EQUAL_UINT(0, Delay_fake.call_count);
}

TEST(NativeIO, RoundDelayUpToTicks)
{
    napms(1);
    napms(20);
    napms(21);
    TEST_ASSERT_EQUAL_UINT(3, Delay_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(1, Delay_fake.arg0_history[0]);
    TEST_ASSERT_EQUAL_UINT(1, Delay_fake.arg0_history[1]);
    TEST_ASSERT_EQUAL_UINT(2, Delay_fake.arg0_history[2]);
}
