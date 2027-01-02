/* AmigaDOS, 68000. Reload each nonresident program before RunCommand.
 * The measured interval excludes loading, file creation and comparison. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <proto/dos.h>
#include <proto/timer.h>

static const char *names[] = {"ALynxLocal", "ALocalGCC"};
static const char *docs[] = {"TestDisplay.html", "TestMarkdown.md", "Test.doc", "TestGuide"};
static const char *labels[] = {"HTML", "Markdown", "AutoDoc", "Guide", "BigHTML"};
static const char *tags[] = {"DICE", "GCC"};
static ULONG samples[2][5][5];
static FILE *csv;

/* Only the volume and drawer part of a local file URL can vary.
 * Keep the file name, anchor, query, line endings and all other bytes. */
static int get_dump(const char *file, int doc, char *buf)
{
    FILE *f = fopen(file, "rb");
    int n;
    char *start, *p, *tail;
    if (!f) return -1;
    n = fread(buf, 1, 8192, f);
    if (ferror(f) || n <= 0 || n >= 8192) n = -1;
    fclose(f);
    if (n < 0 || doc < 2) return n;
    buf[n] = 0;
    if (strlen(buf) != n) return -1;
    start = buf;
    while ((p = strstr(start, "file:///")) != NULL) {
        p += 8;
        tail = strchr(p, '\n');
        if (!tail) return -1;
        while (tail > p && tail[-1] != '/') --tail;
        if (tail - p < 7 || memcmp(tail - 7, "/Tests/", 7)) return -1;
        tail -= 6;
        memmove(p, tail, strlen(tail) + 1);
        start = p;
    }
    return strlen(buf);
}

/* For the separate long test use the fresh GCC dump as the baseline.
 * Compare in chunks so the harness also works with a small stack. */
static int large_match(const char *file, int id)
{
    static unsigned char buf[4096], baseline[4096];
    FILE *f = fopen(file, "rb");
    FILE *g = NULL;
    long total = 0;
    int n, ok = 1;
    if (!f) return 0;
    if (id == 0) {
        g = fopen("Results/GCC-BigHTML.txt", "rb");
        if (!g) ok = 0;
    }
    while (ok && (n = fread(buf, 1, sizeof(buf), f)) > 0) {
        if (g && (fread(baseline, 1, n, g) != n || memcmp(buf, baseline, n)))
            ok = 0;
        total += n;
    }
    if (ferror(f) || total < 150000L) ok = 0;
    if (g) {
        if (fgetc(g) != EOF || ferror(g)) ok = 0;
        fclose(g);
    }
    fclose(f);
    return ok;
}

static int match(const char *file, int doc)
{
    static char a[8192], b[8192];
    char ref[80];
    int n, m;
    sprintf(ref, "Reference/%s.txt", labels[doc]);
    n = get_dump(ref, doc, a);
    m = get_dump(file, doc, b);
    return n > 0 && n == m && !memcmp(a, b, n);
}

static ULONG usec(ULONG ticks, ULONG hz)
{
    ULONG ms = (ticks % hz) * 1000;
    return (ticks / hz) * 1000000 + (ms / hz) * 1000 + ((ms % hz) * 1000) / hz;
}

static int run(int id, int doc, int round)
{
    BPTR seg, fh, old;
    char args[128], path[80];
    struct EClockVal start, end;
    ULONG hz, ticks, us;
    LONG rc, len;
    int ok;
    sprintf(path, "Results/%s-%s.txt", tags[id], labels[doc]);
    if (doc == 4)
        strcpy(args, "-dump -nolist PROGDIR:Docs/lynx_help/Lynx_users_guide.html\n");
    else
        sprintf(args, "-dump %sPROGDIR:Tests/%s\n", doc < 2 ? "-nolist " : "", docs[doc]);
    len = strlen(args);
    printf("%s %s  ", tags[id], labels[doc]);
    fflush(stdout);
    seg = LoadSeg((STRPTR)names[id]);
    if (!seg) {
        printf("Cannot load %s, error %ld\n", names[id], IoErr());
        return 0;
    }
    fh = Open((STRPTR)path, MODE_NEWFILE);
    if (!fh) {
        printf("Cannot write %s, error %ld\n", path, IoErr());
        UnLoadSeg(seg);
        return 0;
    }
    old = SelectOutput(fh);
    hz = ReadEClock(&start);
    rc = RunCommand(seg, 262144L, (STRPTR)args, len);
    ReadEClock(&end);
    SelectOutput(old);
    Close(fh);
    UnLoadSeg(seg);
    ticks = end.ev_lo - start.ev_lo;
    if (!hz || hz > 4000000UL) {
        printf("Invalid E-clock frequency %lu\n", hz);
        return 0;
    }
    us = usec(ticks, hz);
    ok = !rc && (doc == 4 ? large_match(path, id) : match(path, doc));
    if (round) {
        samples[id][doc][round - 1] = us;
        fprintf(csv, "%d,%s,%s,%lu,%lu,%lu,%ld,%s\n", round, tags[id],
                labels[doc], ticks, hz, us, rc, ok ? "PASS" : "FAIL");
        fflush(csv);
        if (ferror(csv)) return 0;
    }
    if (!ok) printf("FAIL, program rc %ld. See %s\n", rc, path);
    else if (round) printf("PASS  %lu us\n", us);
    else puts("PASS");
    return ok;
}

static ULONG average(int id, int doc, int count)
{
    int i;
    ULONG *v = samples[id][doc], sum = 0, lo = v[0], hi = v[0];
    for (i = 0; i < count; ++i) {
        if (v[i] < lo) lo = v[i];
        if (v[i] > hi) hi = v[i];
        sum += v[i];
    }
    if (count == 5) return (sum - lo - hi) / 3;
    return sum / count;
}

int main(int argc, char **argv)
{
    int rounds = 0, first = 0, limit = 4, r, i, j;
    ULONG a, b;
    const char *output;
    if (argc == 2 && !stricmp(argv[1], "quick")) rounds = 1;
    else if (argc == 2 && !stricmp(argv[1], "full")) rounds = 5;
    else if (argc == 2 && !stricmp(argv[1], "big")) {
        first = 4;
        limit = 5;
        rounds = 1;
    } else if (argc != 1) {
        puts("Usage: DiceCompare [quick|full|big]");
        return 10;
    }
    if (first) puts("Lynx Users Guide / one run per compiler, GCC first");
    else puts("ALynxLocal 68000 / four reference dumps");
    if (rounds && !first) puts("Warm-up and verification");
    for (i = first; i < 4; ++i) {
        if (!run(0, i, 0) || (rounds && !run(1, i, 0))) return 20;
    }
    if (!rounds) {
        puts("DICE-nx passed 4/4.");
        return 0;
    }
    output = first ? "Results/BigHTML.csv" :
             rounds == 5 ? "Results/RunAll.csv" : "Results/Quick.csv";
    csv = fopen(output, "w");
    if (!csv) {
        printf("Cannot write %s\n", output);
        return 20;
    }
    fprintf(csv, "round,build,fixture,ticks,hz,microseconds,rc,result\n");
    for (r = 1; r <= rounds; ++r) {
        printf("Round %d/%d\n", r, rounds);
        for (i = first; i < limit; ++i)
            for (j = 0; j < 2; ++j)
                if (!run(first ? 1 - j : (i + r + j + 1) % 2, i, r)) {
                    fclose(csv);
                    return 20;
                }
    }
    if (fclose(csv)) return 20;
    puts(rounds == 5 ? "Mean of middle 3 runs (us)" : "Single run (us)");
    puts("Fixture       DICE-nx     GCC -Os");
    for (i = first; i < limit; ++i) {
        a = average(0, i, rounds);
        b = average(1, i, rounds);
        printf("%-10s %10lu  %10lu\n", labels[i], a, b);
    }
    printf("Saved %s\n", output);
    return 0;
}
