# ALynx 2 for WarpOS, local reader

1 January 2027. Target hardware is an Amiga 4000 with CyberStormPPC
and WarpOS. Both programs linked and passed the emulated checks.
**No test on real hardware yet.**

| Executable | Features | C units | Link map |
| --- | --- | ---: | --- |
| ALynxLocalPPC | Local documents | 168 | offline.map |
| ALynxPPC | Local documents plus HTTP over IPv4 | 171 | local.map |

This branch builds on WarpOS Test 1 and SAS/C offline commit `5dbfd2a`. The Test 1 version
headers retain the original port snapshot `6d89839`. The build reconstructs
the prepared ALynxSC12 inputs from this checkout and verified Lynx 2.9.3
and MD4C 0.6.0 archives. It reuses the SAS/C preparation code and generates
character tables on Linux. No SAS/C installation or starter project is needed.
The WarpOS changes are applied in the build directory.

## Build on Linux x86-64

Tested with Debian 13, GCC 14.2, GNU Make, Bash, Git, Python 3.12,
curl, patch, tar with bzip2 and gzip, and zip. Start in the root of
this ALynx checkout with a fresh tools directory outside the repository.
The [Linux host notes](https://github.com/leifo/stormgcc/tree/6a3795d209271546cb487ef1d1e87fc2cffb737c/cross)
describe the compiler build.

    export ALYNX="$PWD"
    mkdir ../wos-tools
    cd ../wos-tools
    git clone --branch cross-linux-warpos https://github.com/leifo/stormgcc.git
    git -C stormgcc checkout 6a3795d209271546cb487ef1d1e87fc2cffb737c
    bash stormgcc/cross/build.sh
    export STORM_CC1="$PWD/stormgcc/build-cross/build/gcc/cc1"
    git clone https://github.com/AmigaPorts/vasm.git
    git -C vasm checkout de93f7dd067001532cff663730133601edb274cb
    make -C vasm CPU=ppc SYNTAX=std
    git clone https://github.com/AmigaPorts/vlink.git
    git -C vlink checkout ce46ccfda0e30eda5b12b9a5d0259d8eaefdefe9
    make -C vlink
    export PATH="$PWD/vasm:$PWD/vlink:$PATH"

Extract [vbcc_target_ppc-warpos.lha](https://aminet.net/dev/c/vbcc_target_ppc-warpos.lha) and the [AmigaPorts 16.2-rc29 Linux archive](https://github.com/AmigaPorts/m68k-amigaos-gcc/releases/download/v16.2-rc29/m68k-amigaos-gcc-16.2-rc29-x86_64-linux.tar.xz) under this directory. The latter supplies only NDK headers. The former supplies WarpOS headers, library stubs, startup and C runtime. External tools and SDK files are not included.

    export WOS="$PWD/vbcc_target_ppc-warpos/targets/ppc-warpos"
    export NDK="$PWD/m68k-amigaos-gcc-16.2/m68k-amigaos/ndk-include"
    cd "$ALYNX"
    bash ports/lynx-2.9.3/warpos/build.sh
    cd build-warpos
    sha256sum -c SHA256SUMS

The output directory must be new. Pass a different path as the first
argument to build.sh for another build. Set `DOWNLOADS` to an absolute
directory with `lynx2.9.3.tar.bz2` and `v0.6.0` for offline use.
[stage.py](stage.py) checks both hashes. See stage.log, obj-local/*.log,
obj/*.log and link.log for diagnostics.

The [original Test 1 hashes](SHA256SUMS) remain a historical reference.
Each profile keeps its original SOURCE_DATE_EPOCH. The output directory
and package contain checksums for the newly built executables.

Both profiles use a 32 KiB stdio buffer for local documents. The parser
and socket reads still use 4 KiB blocks. The Guide reader tracks successful
reads and seeks locally, including the lookahead for a single CR.
The 68k integer patch is separate and does not apply to WarpOS.

## First checks on the Amiga

Extract `ALynx-2-WarpOS-Reader.zip` in a separate directory and follow
[ReadMe](ReadMe) for requirements and the full test plan. Start in
`ALynx-WOS` in an AmigaShell with WarpOS powerpc.library V15 or newer.

    Stack 262144
    ALynxLocalPPC -version
    Execute CheckPPC

[CheckPPC](CheckPPC) runs five commands offline. Inspect the text and
return codes. Try window and screen modes afterwards, then a plain
HTTP page with Roadshow. Log the CPU, WarpOS version, command, last
output and any fault address. Avoid credentials on unencrypted HTTP.

## What runs where

StormGCC from leifo/stormgcc provides the real powerpc-unknown-storm cc1 backend and its PowerOpen ABI. The Linux port in the compiler repository replaces the compiler's Amiga host path and ARexx integration. The i686 configure host is a historical configuration workaround. GCC builds a 64-bit Linux executable with non-PIE addresses. This is an experimental host port, without a compiler conformance test suite. GNU cpp from the Linux host preprocesses with target headers and explicit defines. The historical assembler and linker are not used.

The startup hunk is 628 bytes of 68k code and data. The WarpOS runtime dispatches to __ppc_startup. The C sources are compiled with -O1 -mcpu=604. Both builds use vasmppc_std and vlink -bamigaehf. Each consists of ten load hunks. The local build has 168 C inputs including the compatibility layer. HTTP has 171. The linker resolved all references. Each profile still has six discarded-const warnings from fwrite calls against the runtime header.

The port provides DOS file metadata, descriptor shims, string functions, a 512 KiB PPC stack request, FPR save/restore and PowerOpen varargs bridges. The latter put r3 through r10 into the parameter home area for specific vbcc runtime and Amiga tag-list calls. The ASL callback originally required an A1 argument on 68k. After a selection, PPC code now checks the display mode. Compile-time checks cover several OS structure sizes and offsets.

The HTTP profile keeps the local file handling and adds Lynx HTTP.c, HTTCP.c, socket reads in HTFormat.c and native_network.c. Socket descriptor zero is valid on Amiga and is independent of stdin. Socket calls use the WarpOS amiga.lib stubs. The HTTP profile handles IPv4, without TLS, FTP or XFD. HTTPS is rejected. No fallback to cleartext was added. The local profile has no socket transport. Neither profile supports directory listings, saving bookmarks or writing the homepage. No AltiVec instructions are required.

## Run tests

    python3 -m pip install unicorn==2.1.4 capstone==5.0.7
    bash check.sh >run.log
    grep '^PASS' run.log

Run from the build directory after build.sh, with Python assertions enabled. The [historical log](tests/tests060.log) covers Test 1. This suite checks 19 cases, including expected failures for a missing socket library and an HTTPS URL. Both profiles run a version check and seven document dumps. A text fixture verifies a 32 KiB request to the low-level reader and the content across a refill. The mock HTTP server accepts a GET to example.test and returns synthetic HTML in blocks of at most 37 bytes. The socket test inspects the argument registers in the Run68K parameter block. Additional checks exercise relocation, strings, URL resolution, formatting, Markdown and OpenWindowTags parameter transfer.

The 68k startup and PPC code run in separate emulators with a simulated RunPPC boundary. The harness replaces OS services, memory allocation, time, locale, environment and low-level file access. It does not open a real screen, contact a network, run a Kickstart ROM or execute powerpc.library. Cache coherency, real task switching, library behavior, interactive input, timing and performance remain unverified.

Unicorn 2.1.4 has a model ordering mismatch. Its [M68K enum](https://github.com/unicorn-engine/unicorn/blob/2.1.4/include/unicorn/m68k.h) assigns value 5 to M68060. The [core table](https://github.com/unicorn-engine/unicorn/blob/2.1.4/qemu/target/m68k/cpu.c) indexes the 68060 at 4 and the M5206 at 5. Index 5 stopped at startup offset 0x5e. The unmodified startup ran with index 4. The harness uses that index and PPC model UC_CPU_PPC32_604E_V2_4. Check the mapping again when changing versions.

An independent Musashi 68040 run checked the HTTP executable's startup, argument packing and return from a simulated RunPPC. This test ends at the CPU boundary and injects return code 12.

    git clone https://github.com/kstenerud/Musashi.git musashi
    git -C musashi checkout 313ebf1bd9f4d0d93341eb5ce21fd8a119e9dbdd
    make -C musashi CFLAGS="-O1 -fPIC"
    gcc -Imusashi muscheck.c musashi/m68kcpu.o musashi/m68kops.o musashi/softfloat/softfloat.o -lm -o muscheck
    python3 -c 'from load import *;open("startup.dat","wb").write(segs[0])'
    ./muscheck <startup.dat

## Input SHA-256

    3c51b7b85fffcd81726dfeb3aa928a3f87aea4e09346143c32acac8879664183  vbcc_target_ppc-warpos.lha
    8dfc9510f01e52cc020a5a86a86a52090ff94fe2484f70113f8b813819d78bc9  m68k-amigaos-gcc-16.2-rc29-x86_64-linux.tar.xz

See the Notices directory in the generated ZIP for license texts. Review third-party runtime redistribution terms before distributing executables.
