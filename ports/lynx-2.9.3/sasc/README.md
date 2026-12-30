# ALynx 2 with SAS/C 6.58

**Test 11 runs in WinUAE.** The 68000 build of `ALynxLocal` links Lynx
2.9.3, libwww-FM 2.14, the native Intuition interface and the four local
readers. The first successful executable was 1,277,076 bytes. See
[results.md](results.md) for the comparison with GCC, the earlier HTChunk
timings and the porting history.

## Generate the Amiga project on Linux or WSL

Use the toolchain and AMISSL_SDK setup in the parent directory's README.
From the repository root, build the integrated GCC port once. Keep the
checkout unchanged while generating the SAS/C project.

    sh ports/lynx-2.9.3/build.sh
    python3 ports/lynx-2.9.3/sasc/prepare.py build-gcc/lynx293/work.XXXXXX build-gcc/ALynxSC11 --references

Replace `work.XXXXXX` with the parent of the ALynx drawer on the
`Distro` line. Choose a new output drawer and ZIP name for each run.
The generator stages the patched sources, generated character tables,
test documents, help, configuration and explicit SMake and SLink rules.
It applies the SAS/C patches only to the staged copy.

Transfer `build-gcc/ALynxSC11.zip` to the Amiga. Omit `--references` to
leave out the four prebuilt GCC probes and the compare target. No GCC
objects or historical SAS/C libraries enter the browser link. The
repository's automated distribution build still produces the GCC browser.

## Build the local viewer on the Amiga

Extract to a fresh drawer on a hard disk. Use SAS/C 6.58 with SC, SMake,
SLink, standard includes and libraries assigned, and the AmigaOS 3 NDK.
No network, AmiSSL or XFD development headers are needed on the Amiga.
From the extracted drawer run

    Stack 262144
    smake local

Use the explicit `local` target. Plain `smake` selects the experimental
network build. The local target compiles 167 objects under `offline/`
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
