# SAS/C Test 11 · Offline browser results

On 30 December 2026 at 23:59:58 the Amiga file listing recorded the
first working **ALynxLocal** built with SAS/C 6.58. Leif Oppermann
compiled and ran it in WinUAE. It uses Lynx 2.9.3 (26 May 2026),
libwww-FM 2.14 and the ALynx 2 Intuition frontend. See
[the build instructions](README.md) to repeat the test.

The test kit used the GCC staging tree at
[6d89839](https://github.com/leifo/alynx2/commit/6d898392be9a3d0dd91665bfe9ae2c1260bd74c8)
plus the SAS/C changes preserved on this branch. The version stamp in
the original kit identifies that staging revision. The original
`ALynxSC11.zip` had SHA-256
`435e0e9f7fef09b4efcf646a77881b2207d55f3e2d3d8e6d75cc7d5a0e70f66c`.
Later kits include these notes and may carry different build metadata.

## Offline browser size

All three builds target the 68000 and use the same local profile and
167 source modules. Each executable includes its own runtime.

| Build | File bytes | Difference from SAS/C | Relative |
| --- | ---: | ---: | ---: |
| GCC 16.2.1b clib2 `-Os` | 1,178,704 | −98,372 | −7.70% |
| SAS/C 6.58 `OPTIMIZE` | 1,277,076 | 0 | baseline |
| GCC 16.2.1b clib2 `-O2` | 1,352,880 | +75,804 | +5.94% |

SLink 6.58 reported a maximum code size of 1,194,852 bytes. Its final
file size agreed with AmigaDOS List. These are disk and linker figures.
Peak RAM, minimum stack and whole-browser speed remain unmeasured.

- **SAS/C** used the supplied SCOPTIONS, including CPU=68000, FAR code,
  data and strings, STRINGMERGE, MATH=IEEE, PARAMETERS=STACK, OPTIMIZE
  and NOSTACKCHECK. SLink used NOICONS and STRIPDEBUG with LIB:c.o,
  scmieee.lib, sc.lib and amiga.lib. The Shell stack was 262,144 bytes.
- **GCC** used the generated local sources, SCOPTIONS include roots and
  defines, ALYNX_LOCAL, `-mcrt=clib2 -m68000 -std=c90 -fcommon
  -fno-strict-aliasing`, and one optimisation level for all modules.
  The link used `-lm` without LTO. Sizes are after m68k-amigaos-strip.
  Before stripping, the files were 1,227,084 and 1,401,260 bytes
  respectively. The normal GCC distribution uses a different module
  list, mixed optimisation and LTO.

## Functional checks

The SAS/C Shell transcript was compared with both stripped GCC builds
under vamos (68000, 8 MiB RAM, 256 KiB stack, bsdsocket.library disabled).
Decode the Amiga log as Latin-1 and the captured vamos output as UTF-8.
Replace only the local volume and drawer prefix in file references.
All four dumps then matched character for character, including line breaks.

| Fixture | Command options | Verified behaviour |
| --- | --- | --- |
| TestDisplay.html | `-dump -nolist` | German characters, link text, hidden script and visible text after it |
| TestMarkdown.md | `-dump -nolist` | Contents, umlauts, nested list, code, table and literal HTML |
| Test.doc | `-dump` | Two contents links and a third SEE ALSO link back to Open. External and missing names stay plain text. |
| TestGuide | `-dump` | Guide detection without a suffix, main node only and a link to the chapter |

The SAS/C executable opened TestDisplay.html on Own Screen and returned
to the Shell. The tester confirmed the display visually. The transcript
alone cannot verify styling, mouse input or screen switching. Separate
GCC checks covered the guide chapter, default local help and refusal of
an HTTPS URL with networking disabled. No physical 68000 run is recorded.

## HTChunk microbenchmark

An earlier WinUAE run with JIT enabled used the standalone HTChunk
probe. The timing unit is microseconds per 10,000 verified records.
The sizes below belong to the Bench programs with the timing loop.

| Program | Bytes | Run 1 | Run 2 | Run 3 | Median |
| --- | ---: | ---: | ---: | ---: | ---: |
| BenchO2 (GCC -O2) | 25,148 | 5,509 | 5,617 | 6,230 | 5,617 |
| BenchOs (GCC -Os) | 24,568 | 7,067 | 6,756 | 6,688 | 6,756 |
| BenchSC (SAS/C OPTIMIZE) | 11,076 | 16,528 | 16,882 | 16,725 | 16,725 |

Each program warms up once, then times complete batches for at least two
seconds. A batch clears a growable buffer 100 times, appends 100 records
each time, emits UTF-8, adds a terminator and verifies every byte.
`smake compare` rotates execution order over three rounds. The runtimes
reported 1,000 ticks/s for SAS/C and 50 ticks/s for GCC. All nine runs
passed. Keep CPU, JIT and memory settings fixed within a comparison.

GCC -O2 achieved about 2.98 times the median throughput of SAS/C on
this probe. BenchSC was the smallest. This measures buffer operations,
allocation and verification. It cannot establish a rendering speed ratio.
The shorter SAS/C ChunkTest also passed (10,856 bytes, one 14 ms sample).

## Porting record

| Test | Findings and changes |
| --- | --- |
| 1–2 | The initial project inherited clib2 feature probes and included socket headers too early. Expose off_t before LYatoll and separate the five rendering modules from network SDKs. |
| 3–4 | Isolate SMake timestamp issues in the bench drawer. Adapt C99 menu, pen, ASL hook and requester initialisation in ui-c90.patch. Older NDK declarations and legacy AMMS key names still blocked the frontend. |
| 5–6 | Use APTR for EasyRequestArgs, remove the UI snprintf dependency and exclude AMMS. A fresh run built 81 frontend, three reader and five renderer objects. MD4C hit Error 20 on offsetof in a compile-time check. |
| 7 | Use the combined size of the first two OFF fields as a lower bound before prev. All 35 core and 20 libwww checks compiled. MarkdownTest linked at 124,800 bytes and passed ten checks. This brought isolated coverage to 147 of 175 browser modules across different profiles. |
| 8–9 | Separate offline objects from the SDK build. Keep AmigaDOS paths such as T: intact. Drop the clib2 sys/ioctl.h and terminal size probes. Intuition resize gets its dimensions from Curses. |
| 10 | Guard S_IFIFO and S_IFCHR separately. HTFile compiled, then the socket path in HTFormat required ENOTCONN and ECONNRESET. |
| 11 | Exclude socket-only HTFormat routines from the local build and retain the shared input buffer and file readers. Add CheckLocal to collect further compiler failures. The 167-object local profile linked and ran. |

The full project lists 175 browser objects. The offline link omits
native_network, native_xfd, HTTCP, HTTLS, HTTP, HTGopher, HTFTP, HTFinger
and HTTelnet, then adds Local.c. The generator extracts shared URL
helpers from HTTP.c and LYatoll from HTFTP.c into LocalURL.inc.
Keep the original network implementations for the SDK build.

## Open checks

- **Version date.** AmigaDOS `Version ALynxLocal FILE FULL` reported
  `ALynx 2.0 (25.07.21)`. The staged header says `30.12.2026` and
  `ALynxLocal -version` reported 30 December 2026 at 23:59:09.
  Inspect the actual SAS/C binary's embedded $VER string and record
  the AmigaDOS Version command revision before assigning a cause.
- **Warnings.** The surviving build log starts during TRSTable.c and
  contains 112 compile commands. It records 335 warnings in that excerpt.
  Of these, 182 concern dead assignments, 82 unused static variables
  (76 named rcsid), 22 possible uninitialised reads and 49 other warnings.
  Review parsdate, HTMIME, HTRules and MD4C. In HTRules.c, check that
  scanning the optional maxbytes field succeeded before using it. No
  link failures or unresolved symbols appeared in the SLink output.
- **Performance.** Compare all three builds on identical cached local
  pages with the same emulator settings and output method. Measure
  startup, rendering and peak memory separately. Report real hardware
  independently.
- **Scope.** Verify Workbench Window, resize, Public Screen and navigation
  on the SAS/C build. Validate socket and SDK integration separately.
