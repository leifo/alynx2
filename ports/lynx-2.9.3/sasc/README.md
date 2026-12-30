# ALynx 2 with SAS/C 6.x

This experimental project targets SAS/C 6.58 and a 68000. It takes the
current patched Lynx 2.9.3 sources, character tables, Intuition UI and
Markdown reader from the same revision as the GCC build. The compiler,
its libraries and third-party SDKs are separate. No objects from GCC or
Peter's old SAS/C libraries are linked into the browser.

## First test on the Amiga

Unpack the prepared ZIP on a hard disk, open a Shell and change to the
ALynxSC drawer. Use your normal SAS/C installation with SC, SMake, SLink
and the standard includes and libraries assigned. Start with just these
commands, without any networking SDKs.

    Stack 262144
    smake check

Expect `PASS HTChunk, 10000 records` and, where available, a clock reading.
On failure save the **first** compiler diagnostic and the SC version.
If SMake itself is the problem, run the SC command from the ChunkTest rule
in SMakefile, then run ChunkTest.

The probe compiles the original HTChunk.c from libwww. Small headers in
probe/ supply only the allocation, tracing and type definitions needed by
this test. It exercises buffer growth, block writes, UTF-8 output and
termination. It verifies every byte before reporting success.

With a ZIP prepared using --references, run the three programs from
the same Shell under identical CPU, JIT, memory and disk settings.

    ChunkTest
    ChunkO2
    ChunkOs
    List Chunk#?

ChunkTest is your SAS/C build. ChunkO2 and ChunkOs are stripped 68000
GCC builds with clib2. Record file sizes and the median of several runs.
Divide ticks by ticks/sec for each program. Timer resolution and runtime
libraries can dominate this short test. These results tell us about the
buffer workload only. For browser workloads see optimization.md in the
parent directory of the repository project.

## Moving on to the browser

Install AmigaOS 3 NDK headers, AmiTCP-compatible bsdsocket headers, the
AmiSSL 6.2 SDK and xfdmaster development headers. Add their include roots
to SCOPTIONS or merge their include trees under sdk/ so files such as
sdk/proto/amissl.h and sdk/proto/xfdmaster.h resolve. Keep the matching
SAS/C pragmas. Old net.lib and usr.lib are not dependencies.

    smake render
    smake all

The first target builds SGML, HTML, GridText, UCAux and HTChunk using the
full browser headers. The second compiles all modules and links ALynx in
the project drawer, alongside lynx.cfg and lynx_help. After editing a
shared header remove the generated obj/#?.o files before rebuilding.
For the first run keep the large Shell stack and try local pages first.

    ALynx -dump -nolist TestDisplay.html
    ALynx -term=screen TestMarkdown.md

**Port status** — The SAS/C compiler has not yet been run. The project is
ready for compiler diagnostics. Expect some porting work before a complete
executable links and runs. Check C99 constructs in MD4C, the availability
of snprintf and Unix file functions, and the SDK library-base declarations.
The profile starts from cross-configure results with clib2-specific options
removed. The socket adapter uses native BSD handles and the AmiSSL SDK's
D1 workaround. Verify those calls on a 68020+ before testing HTTPS.
Check AmigaDOS paths, file URLs, temporary files and offline startup too.
The GCC browser remains the reference for features and behaviour.

## Regenerating on a build host

From the repository root, follow the parent README for the GCC toolchain
and AMISSL_SDK. Use the exact fresh directory shown by build.sh in place
of work.XXXXXX, and a new output directory. Keep the checkout unchanged
between the two commands.

    sh ports/lynx-2.9.3/build.sh
    python3 ports/lynx-2.9.3/sasc/prepare.py build-gcc/lynx293/work.XXXXXX build-gcc/ALynxSC --references

The generator uses the object names as the source list and adds the
native support files. It writes explicit SMake rules, ALynx.lnk and a
ZIP with one ALynxSC drawer. Omit --references for a source-only project.
No Python, configure, GCC or downloads are required on the Amiga.
