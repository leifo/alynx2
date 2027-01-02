# ALynxLocal with DICE-nx 3.20.0

This experimental target builds the offline ALynx 2 viewer for a 68000 running
AmigaOS 3.x. It uses the 167 C modules from the [SAS/C profile](../sasc/README.md),
the IEEE path and 16 KiB file reads. The browser, its local compatibility unit
and the Amiga comparison tool are built by DICE. GCC is used separately for
staging and for an independent reference executable. All steps run locally.

## Run the kit

Extract ALynxDICE to a writable volume and change to that drawer. Use a standard
AmigaOS installation with the system IEEE math libraries. Start with 2 MiB of
Chip RAM and 8 MiB of Fast RAM. The launchers set a 256 KiB stack.

| AmigaShell command | Result |
| --- | --- |
| `Execute CheckDumps` | Compare DICE output for HTML, Markdown, AutoDoc and AmigaGuide with the four GCC references. |
| `Execute Quick` | Verify both programs, then time each once per document. |
| `Execute RunAll` | Verify, then collect five runs per program and document in alternating order. Print the mean after excluding the fastest and slowest runs. |
| `Execute BigHTML` | Run the 211,546-byte Lynx Users Guide once per browser, GCC first. Compare the entire pair of dumps. This can take minutes on an unaccelerated 68000. |
| `Execute RunLocal` | Open TestDisplay.html on an Intuition screen. |

The programs reload before each timed invocation. The E-clock interval brackets
RunCommand and includes startup, reading, rendering, dump writes and shutdown.
It excludes loading and relocation, creating the output file and comparing it.
See Results/Quick.csv, Results/RunAll.csv and Results/BigHTML.csv for raw samples.
Copy them before repeating a test. Keep CPU speed, JIT setting and volumes fixed.
The single long run is sensitive to cache state. None of these timings covers
interactive display speed.

Reference files use Latin-1 and LF. The first two cases use -dump -nolist,
the other two use -dump with references. Only the local prefix before Tests/
in the file links of AutoDoc and AmigaGuide may change. The host checks both
outputs against each other, tests content and verifies the four recorded hashes.
A changed Guide query must fail even when the browser returns success.

## Build on Linux

Install the tools for the [68k build](../68k/), including the AmigaDev
m68k-amigaos GCC toolchain (tested with 16.2.1b, clib2), native C compiler,
GNU make, patch, lha, Python 3, zip and unzip. Use a short build path without
spaces. For verification the tested versions are amitools 0.11.0 and
machine68k 0.5.3 with the vamos launcher on PATH.

Set DICE_LHA to the [3.20.0 release archive](https://github.com/dice-nx/dice-nx/releases/tag/3.20.0)
and NDK to the directory containing Include_H and lib from
[NDK 3.2 R4](https://aminet.net/package/dev/misc/NDK3.2).

From the repository root, with the usual AMISSL_SDK set for the staging step,
run the following command.

    bash ports/lynx-2.9.3/dice/build.sh /tmp/alynx-out

For an offline rebuild, extract Source.zip from the test kit on Linux. From
the directory containing stage/ and dice/ run the following command instead.

    STAGE="$PWD/stage" bash dice/build.sh /tmp/alynx-out

That route uses the included clean IEEE staging input. It needs no network,
AmiSSL SDK or SAS/C installation. The compiler tools and the NDK are external
dependencies for both routes. The script creates a fresh build directory,
retains the compiler log, intermediate files and kit, and prints the ZIP path.
The build date and compiler timestamps can change executable hashes.

## Implementation notes

* build.sh verifies the DICE archive, applies ieee.patch in a temporary SDK,
  builds the Linux stage1a tools and makes autol.lib from the DICE sources.
  The original host stub asserts on floating-point constants. The patch
  converts IEEE single and double literals into high-word-first target data.
  It assumes a normal IEEE Linux host and does not implement FFP.
* port.py works on a private copy of the prepared C sources. Changes cover
  the DICE preprocessor, C declarations, console base, break handler and
  the ASL A1 callback. The other targets keep their original sources.
* dc1, das and dlink use the large code and data models. In src/HTML.c
  two dense switch tables exceed PC-relative range. The build expands the
  256 entries to absolute JMP plus NOP, changes the index stride and widens
  out-of-range branches reported by das with inverse conditions and JMP.
  No 68020 long branches or GCC-built browser objects are used in ALynxLocal.
* compat.c supplies memchr, the C locale and a timezone-free gmtime for
  DICE. Both builds keep putenv changes local to one invocation. The offline
  profile excludes networking, XFD, directory browsing and bookmark saving.
  DICE can warn about the unused local choices in LYOptions.c.
* ALocalGCC uses -mcrt=clib2 -m68000 -std=c90 -Os -fcommon
  -fno-strict-aliasing and -lm, stripped without LTO.

## Cycle comparison

From the repository root, pass the extracted kit directory to this command.

    python3 ports/lynx-2.9.3/dice/verify.py /path/to/ALynxDICE --cycles

The cycle counter reports guest code in the running task, with host-side
AmigaOS calls excluded. It provides a CPU comparison. Use the Amiga runner for elapsed time or
physical hardware measurements. The examples below use base 85ba757, 68000,
8 MiB RAM, 256 KiB stack and bsdsocket.library disabled. Small variations
are possible. The four short inputs heavily weight program startup.

| Input | GCC -Os, million cycles | DICE-nx, million cycles | DICE overhead |
| --- | ---: | ---: | ---: |
| HTML | 26.85 | 34.44 | 28% |
| Markdown | 32.96 | 43.84 | 33% |
| AutoDoc | 23.33 | 31.35 | 34% |
| AmigaGuide | 20.25 | 27.57 | 36% |
| Lynx Users Guide | 1,100 | 1,188 | 8% |

The long dump was identical across both compilers at 160,409 bytes. Tests also
covered the local help, a direct chapter link and refusal of HTTPS. A separate
FS-UAE check used an emulated 68000 with AROS, 2 MiB Chip RAM, 8 MiB Fast RAM
and sockets disabled. WinUAE and a physical Amiga need separate timing runs.
