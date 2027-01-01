# ALynxPPC for WarpOS

The regular build combines the HTTP/IPv4 browser with the batched 68k
renderer from Bench 0.3. All 171 C units use StormGCC 16.2.0 targeting
`powerpc-unknown-warpos`, `-mcpu=604 -O2`, without LTO. The unit list
includes the local document readers, HTTCP, HTTP and native_network.
Sequential local files request 32 KiB, parser and socket blocks remain
4 KiB and AmigaGuide tracks its byte offset locally.

The program runs on AmigaOS 3 with WarpOS. It does not need AltiVec.
Local documents work without a TCP/IP stack. HTTP requires bsdsocket.library.
HTTPS is rejected without a cleartext fallback. Use the 68k ALynx build
for AmiSSL, FTP or XFD. Directory listings and writing bookmarks or
the homepage are not available in this PPC port.

## Build on Linux x86-64

Use absolute paths without spaces. The pinned
[StormGCC instructions](https://github.com/leifo/stormgcc/tree/fb78a5caba984ad088494024363abd7c9158bfcc/warpos16)
list host dependencies including binutils-powerpc-linux-gnu. The tool
build includes a vlink fix for mixing ELF and EHF. Build both assemblers.

    export ALYNX="$PWD"
    git clone https://github.com/leifo/stormgcc.git ../stormgcc
    export STORM=$(realpath ../stormgcc)
    cd "$STORM"
    git checkout --detach fb78a5caba984ad088494024363abd7c9158bfcc
    JOBS=4 bash warpos16/build.sh
    bash warpos16/build-tools.sh
    make -C build-warp-tools/vasm CPU=m68k SYNTAX=mot
    export PATH="$STORM/build-warp-tools/vasm:$STORM/build-warp-tools/vlink:$PATH"
    cd "$ALYNX"

Set `WARP_CC` only if the compiler lives outside the default
`$STORM/build-warpos16/install/bin`. The PPC build uses GCC's own stdarg
header and the WarpOS SDK startup and runtime. It does not need SAS/C,
the old StormGCC compiler or the 68k GCC compiler.

Extract [vbcc_target_ppc-warpos.lha](https://aminet.net/dev/c/vbcc_target_ppc-warpos.lha) and the [AmigaPorts 16.2-rc29 Linux archive](https://github.com/AmigaPorts/m68k-amigaos-gcc/releases/download/v16.2-rc29/m68k-amigaos-gcc-16.2-rc29-x86_64-linux.tar.xz) under a separate SDK directory. The latter supplies only NDK headers. The former supplies WarpOS headers, library stubs, startup and C runtime. External tools and SDK files are not included.

    export WOS=/path/to/vbcc_target_ppc-warpos/targets/ppc-warpos
    export NDK=/path/to/m68k-amigaos-gcc-16.2/m68k-amigaos/ndk-include
    bash ports/lynx-2.9.3/release.sh ALynxPPC

The ZIP is in `build-gcc/release/ALynxPPC/`. Use an optional second
argument for another output root. For offline builds set `DOWNLOADS`
to a directory with `lynx2.9.3.tar.bz2` and `v0.6.0`.
[stage.py](stage.py) verifies both hashes. Each build has a fresh work
directory. See browser/stage.log, browser/obj/*.log and browser/link.log.

## Tests

Use Python with unicorn 2.1.4 and capstone 5.0.7. From a fresh build run

    bash build-gcc/release/ALynxPPC/work.*/browser/check.sh

If several work directories exist, substitute the printed directory for
`work.*`. The suite checks the linked program, ABI, batched graphics,
document dumps, a 32 KiB refill, a simulated HTTP exchange and failures
for absent networking and HTTPS. The graphics test runs the actual 68k
callback and verifies two rectangles in one transfer. Library vectors
and network replies are simulated. These checks do not verify physical
WarpOS task switching, screen output or the TCP/IP stack.

On an A4000 with CyberStormPPC, unpack the ZIP in a separate drawer,
open ALynx-WOS in the Shell and run `Execute CheckPPC` offline.
[ReadMe](ReadMe) covers interactive and HTTP checks. Use `-wosprobe`
for the PPC to 68k handshake, `-wosstats` to count transfers at exit,
and `-wosdirect` to compare unbatched drawing.

## Comparison builds

[Bench 0.3](../bench03/README.md) still produces the four offline
variants. The Storm295-O1 control alone requires STORM_CC1.
[Historical Test 1](https://github.com/leifo/alynx2/tree/6ea39778542e6352cf628b868bdc3bdad67a9728/ports/lynx-2.9.3/warpos)
documents the previous two-program build and its older test logs.

## Input SHA-256

    3c51b7b85fffcd81726dfeb3aa928a3f87aea4e09346143c32acac8879664183  vbcc_target_ppc-warpos.lha
    8dfc9510f01e52cc020a5a86a86a52090ff94fe2484f70113f8b813819d78bc9  m68k-amigaos-gcc-16.2-rc29-x86_64-linux.tar.xz

See the Notices directory in the generated ZIP for license texts. Review third-party runtime redistribution terms before distributing executables.

### Decimal comma regression

The WarpOS check runs TestMarkdown.md with simulated decimal point and
decimal comma OS preferences. Only the OS locale calls are simulated.
The linked C library and Lynx startup run unchanged. After startup the
test checks the runtime decimal point before calling Lynx user_message
with the first-page status format `-more- %.67s`. It captures the text
sent to statusline for short, exact and overlong URLs. The ordinary dump
path alone does not display that status line.

The pre-fix GCC browser passed the point case and failed the comma case
at the runtime check. Both the fixed GCC browser and the vbcc PPC
benchmark passed both cases. This catches the regression before invoking
the formatter with an incompatible numeric locale.
