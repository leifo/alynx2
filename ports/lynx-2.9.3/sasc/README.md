# ALynx 2 with SAS/C 6.58

**Test 11 runs in WinUAE.** The 68000 build of `ALynxLocal` links Lynx
2.9.3, libwww-FM 2.14, the native Intuition interface and the four local
readers. The first successful executable was 1,277,076 bytes. See
[results.md](results.md) for the comparison with GCC, the earlier HTChunk
timings and the porting history.

## Regular project ZIP

From the repository root run `bash ports/lynx-2.9.3/release.sh sasc`.
Use the same host toolchain and AMISSL_SDK as for the 68k build.
Take `build-gcc/release/SASC/ALynx-SASC-<commit>.zip` to the Amiga.
The script creates a separate IEEE staging build for the generated
headers and file list. Its temporary GCC binary stays on the build host.
Extract the ALynx-SASC drawer and its .info file together. Run
**Setup-SASC**, **Build** and **RunLocal** or use `smake local`.
The supplied project builds the offline viewer. Benchmark data and
the commercial SAS/C toolchain are separate.

## Test 14 and ALynx Bench 0.3

Add `--benchmark-kit /path/to/ALynx-Bench` to the generator below and
use a fresh output name such as ALynxSC14. The input is the local 0.2
drawer. After Build, run `Execute QuickSC` and `Execute RunSC` from the
project drawer. See the [benchmark notes](../bench03/README.md).
The benchmark build uses the same SCOPTIONS as Test 13. Keep the
default IEEE profile for a comparable result.

## Generate the Amiga project on Linux or WSL

Use the toolchain and AMISSL_SDK setup in the parent directory's README.
From the repository root, build the integrated GCC port once. Keep the
checkout unchanged while generating the SAS/C project.

    ALYNX_INTEGER=0 ALYNX_BENCH=0 sh ports/lynx-2.9.3/build.sh
    python3 ports/lynx-2.9.3/sasc/prepare.py build-gcc/lynx293/work.XXXXXX build-gcc/ALynxSC13 --references

Replace `work.XXXXXX` with the parent of the ALynx drawer on the
`Distro` line. Choose a new output drawer and ZIP name for each run.
The generator stages the patched sources, generated character tables,
test documents, help, configuration and explicit SMake and SLink rules.
It applies the SAS/C patches only to the staged copy.

Transfer `build-gcc/ALynxSC13.zip` to the Amiga. Omit `--references` to
leave out the four prebuilt GCC probes and the compare target. No GCC
objects or historical SAS/C libraries enter the browser link. The
GitHub Actions build produces the GCC browser.

## Workbench setup (Test 13)

Extract the drawer and its sibling .info file together. With SAS/C
installed and SC: assigned, double-click **Setup-SASC** once. Reopen
the drawer if the icons are not immediately visible. Double-click
**Build**, wait for SLink to finish, then double-click **RunLocal**.

The standard ZIP includes only our own Workbench icons. Setup-SASC
runs via C:IconX or with `Execute Setup-SASC` in the project drawer.
It checks all missing sources before copying any icons. It keeps existing
icons, copies the other ones byte for byte from SC:starter_project and
leaves SCOPTIONS, Debug and subdirectories alone. The layout follows
your installed starter icons. Use Workbench Clean Up if they overlap.

| Icon | Action |
| --- | --- |
| Setup-SASC | Install missing Build, SCoptions, Edit and Find icons from the local SAS/C installation. |
| Build | Start `SC:C/SMake` in the project drawer. The first target builds `ALynxLocal`. |
| SCOPTIONS | Open `SC:C/SCOpts`. Save project options, then use Build again. |
| RunLocal | Start the last successful executable with `TestDisplay.html` on Own Screen via `C:IconX`. |
| Edit, Find | Launch `SC:C/SE` and `SC:C/SMFind`. |
| ReadMe | Open the short instructions in MultiView. |

The supplied SCOPTIONS match Test 11. Keep the include paths, defines,
FAR settings, stack parameters and IEEE maths. Leave automatic linking
disabled. The makefile controls object paths, ALYNX_LOCAL and SLink.
Local.lnk selects the libraries. The starter debugger is omitted because
the tested link strips debug information and generates no executable icon.

Every offline object depends on SCOPTIONS. To undo an experiment, use
SCOpts > Project > Restore from... and select `SCOPTIONS.saved`, then
Save and Build. RunLocal sets a 256 KiB stack for the viewer. Use the
Shell instructions below if the Workbench build needs a larger stack
or you need to capture a build log.

For a private kit with icons already installed (Test 12), you can still
pass `--starter-project /path/to/starter_project.lha` to prepare.py
(requires host `lha pq`) or pass the extracted drawer with the sibling
.info file. This embeds your SAS/C icons in place of Setup-SASC.

## Build the local viewer on the Amiga

Extract to a fresh drawer on a hard disk. Use SAS/C 6.58 with SC, SMake,
SLink, standard includes and libraries assigned, and the AmigaOS 3 NDK.
No network, AmiSSL or XFD development headers are needed on the Amiga.
From the extracted drawer run

    Stack 262144
    smake local

From Test 12, plain `smake` and `smake local` both build the viewer.
Use `smake all` for the experimental network browser.
The local target compiles 167 objects under `offline/`
with `ALYNX_LOCAL`, then SLink reads `Local.lnk` to create `ALynxLocal`.
Keep the large Shell stack for the tests. The minimum stack is unknown.

After a compiler failure, keep the first diagnostic and run

    Execute CheckLocal

This optional script checks the remaining sources with the same flags.
It skips existing offline objects, writes only `bench/CheckLocal.o` and
continues through return code 20. Search for `FAILED`. If SLink fails,
keep its full list of unresolved symbols instead. After changing shared
headers, rebuild in a fresh drawer to avoid stale objects.

## Check the result

    List ALynxLocal
    Version ALynxLocal FILE FULL
    ALynxLocal -version
    ALynxLocal -dump -nolist TestDisplay.html
    ALynxLocal -dump -nolist TestMarkdown.md
    ALynxLocal -dump Test.doc
    ALynxLocal -dump TestGuide
    ALynxLocal -term=screen TestDisplay.html

Check the expected output in [results.md](results.md). In Own Screen,
follow the second-page link, go Back and use Project > Open File on
`TestGuide`. Follow its chapter link. Starting without a URL uses the
local STARTFILE. Workbench Window, resize and Public Screen need separate
checks on this SAS/C build.

The local profile omits network transports, XFD unpacking, directory
browsing, changing the working directory, writing bookmarks and saving a
homepage. Test with the supplied local documents.

## Isolate a build problem

| SMake target | What it checks |
| --- | --- |
| `check` | Build and run ChunkTest on 10,000 verified HTChunk records. |
| `compare` | Build BenchSC, then run it and the two GCC references three times each in rotating order. Requires `--references`. |
| `BenchSC` | Build the longer SAS/C timing probe alone. |
| `markdown` | Build and run MarkdownTest with MD4C, the entity table and HTML renderer. Expect `PASS Markdown, 10 checks`. |
| `readers` | Compile HTAmigaGuide, HTAutoDoc and HTMarkdown. |
| `render` | Compile SGML, HTML, GridText, UCAux and HTChunk with Lynx headers. |
| `core` | Compile 35 modules including forms, history, configuration and startup. |
| `libwww` | Compile 20 library modules including URL, anchor and MIME handling. |
| `intuition`, `curses` | Compile three native UI modules and 78 other frontend objects independently. |
| `frontend` | Run intuition followed by curses. |

The reader, renderer, core and libwww checks use `ALYNX_RENDER_ONLY`
and deliberately repeat compilation into `bench/` to avoid SMake timestamp
problems. The frontend targets use `obj/`. Never mix objects between
`bench/`, `offline/` and `obj/`.

## Experimental network target

`smake all` describes a 175-object build of `ALynx` with `ALynx.lnk`.
It has not been validated with SAS/C. It needs AmiTCP-compatible socket
headers, the AmiSSL 6.2 SDK and xfdmaster development headers with SAS/C
pragmas. Add include roots to SCOPTIONS or put the trees under `sdk/`
so that files such as `sdk/proto/amissl.h` resolve.

Check library bases, Unix runtime dependencies, temporary files, native
BSD handles and the AmiSSL D1 workaround. Verify offline startup before
testing HTTP, then HTTPS on a 68020 or newer. The existing GCC browser
remains the reference for network behaviour.
## Setup regression checks

Test 13 was exercised on an emulated 68000 (FS-UAE, AROS m68k).
A test launcher read the drawer and project icons through icon.library
and sent a Workbench startup message to C:IconX. The Shell tests used
Execute. Repeat these checks in disposable project and compiler copies.

| Initial condition | Expected result |
| --- | --- |
| Fresh project, SC: assigned | Four icons match the starter files byte for byte. SCOPTIONS stays unchanged. No Debug tool or source icons appear. |
| Second run, customised Build.info | No replacement or timestamp changes. |
| Only Build.info present | Only SCOPTIONS.info, Edit.info and Find.info are added. |
| Missing Find.info in the starter drawer | Report the missing file before copying anything. |
| Missing SC: assignment or SMakefile | Stop with an error and leave the drawer unchanged. |

These checks cover setup only. The SAS/C compiler run described in
results.md was performed separately in WinUAE.
