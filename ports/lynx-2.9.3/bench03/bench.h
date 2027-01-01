#ifndef BENCH_H
#define BENCH_H
extern int benchRuns;
extern int benchBufferKiB,benchLocalPos,benchOnly;
extern struct BenchIO { unsigned long reads,bytes,blocks,tell,ftell_calls,seeks; } benchIO;
extern int benchStartRead(const char *),benchFinishRead(void),benchReading(void);
extern int benchReadBlock(char *,int);
extern unsigned long benchHz,benchCost,benchUs(unsigned long);
extern int benchComplete;
extern int benchArgs(int *, char ***);
extern unsigned long benchNow(void), benchBatches(void), benchFailures(void);
extern int benchPoll(void), benchSetup(void), benchEnd(void), benchWrite(const char *);
extern const char *benchFile(int);
extern unsigned long benchCrc(int), benchLength(int), benchCpu(void), benchOS(void);
extern char benchOut[], benchDir[];
extern unsigned long benchMD;
extern void benchDropCache(void);
extern int benchHasLink(const char *,int,int);
/* BENCH_ENGINE is generated for each compiler/profile by install.py. */
#ifdef VERIFY_ONLY
#define BENCH_CLOCK "Simulated"
#define BENCH_SCREEN "Test-ANSI"
#else
#define BENCH_CLOCK "ReadEClock"
#define BENCH_SCREEN "PAL640x256x3"
#endif
#endif
