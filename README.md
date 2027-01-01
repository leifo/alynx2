# ALynx 2

**Back to the roots. Back on the web.**

ALynx 2 is a native text-mode web browser for AmigaOS 3.0+ (68000+).
This branch pairs **Lynx 2.9.3** with an Intuition interface that runs
in a Workbench window, on its own screen or on a public screen.

Read local HTML, Markdown, AmigaGuide and AutoDoc files offline. HTTP
uses bsdsocket.library. The same executable enables HTTPS automatically
on a 68020 or newer with AmiSSL 6.2. The supplied homepage is
`http://www.example.com/` on all CPUs. Fast RAM is recommended.

## ALynx 2.0 RC1 for 68k

Unpack into a new drawer. From AmigaShell, run `ALynx ALynx.guide` for
the [user manual](ports/lynx-2.9.3/ALynx.guide) or `ALynx -book` for
the bookmark list. Both work offline. The ZIP also includes the manual
as a self-contained HTML page and a [quick start](ports/lynx-2.9.3/START-HERE.txt).

The Bookmarks menu lists saved pages. Use RAmiga+A to add a document
or link and RAmiga+V to view the list. The supplied file contains Example
Domain, DuckDuckGo Lite and a1k.org. Back up your list first. ALynx reads
the file in HOME if set. Otherwise copy your previous `lynx_bookmarks.html`
over the supplied list beside ALynx to keep your bookmarks.

Read [the compiler comparison](ports/lynx-2.9.3/Docs/Compilers.md) for
the measurements behind the single 68k executable.

## Distribution profiles

| Program | Target | Compiler | Local file buffer |
| --- | --- | --- | ---: |
| ALynx | 68000+ with INT1, no hardware FPU required | Amiga GCC 16.2.1b, clib2, `-Os`, selective LTO and five `-O2` units | 16 KiB |
| ALynxPPC | WarpOS PPC 604, batched 68k drawing | StormGCC 16.2.0, `-O2` without LTO | 32 KiB |

The HTTPS support above applies to **ALynx**. **ALynxPPC** reads local
files and supports plain HTTP over IPv4. It has no TLS or FTP support.
Both use a local AmigaGuide position counter and 4 KiB parser and socket blocks.

## One source tree, three targets

Use `alynx-unified` for changes to the common browser and Intuition UI.
Edit the shared code once in [src_curses](src_curses) and the
[Lynx port](ports/lynx-2.9.3). The three target folders contain the
platform-specific build steps. All three use **ALynx**, **Dark ANSI**
and **Use WB Palette**. Old MagicWB and NComm ANSI preferences migrate
on save. Window refits redraw the border and scrollbar.

Run `bash ports/lynx-2.9.3/release.sh all` from the repository root.
Replace `all` with a target below to build it independently. Each
directory under `build-gcc/release/` receives a separate ZIP.

| Target | Build script | Output directory | Contents |
| --- | --- | --- | --- |
| `68k` | [68k](ports/lynx-2.9.3/68k/build.sh) | `ALynx/` | 68000+ executable, HTTPS on 68020+ with AmiSSL |
| `ppc` | [warpos](ports/lynx-2.9.3/warpos/build.sh) | `ALynxPPC/` | WarpOS executable, HTTP/IPv4 and local files |
| `sasc` | [sasc](ports/lynx-2.9.3/sasc/build.sh) | `SASC/` | Workbench project for the offline viewer ALynxLocal |

See the [68k](ports/lynx-2.9.3/README.md#reader-and-arithmetic-profiles)
and [PPC](ports/lynx-2.9.3/warpos/README.md) toolchain instructions.
The [SAS/C project](ports/lynx-2.9.3/sasc/README.md) uses the 68k
toolchain for staging and SAS/C 6.58 on the Amiga for compilation.
The original `ALynx` and `ALynxPPC` command names still work.

The other CPU, compiler and arithmetic variants stay in the
[Bench 0.3 matrix](ports/lynx-2.9.3/bench03/README.md).
See the [A4000 results and rationale](https://github.com/leifo/alynx2/tree/5b39b4dcea8433f8146a1286f785eeea38451b5f/0.3/2027-01-01-a4000-060-ppc-pal).

## Build and test

Run the [local Unity Fixture, fff and pytest suite](tests/README.md) with
`python3 -m pytest -q` after installing `tests/requirements.txt`.
The [reusable test kit](tests/kit/README.md) also supports Amiga 68000,
68020, 68060 and WarpOS PPC cross-builds.

[GitHub Actions](https://github.com/leifo/alynx2/actions/workflows/amiga-build.yml)
runs three independent jobs on each branch push or manual run.
The two browsers use separate drawers and different `lynx.cfg` defaults.
Each successful job keeps its ZIP under **Artifacts** for 30 days.

- `ALynx-68k-<commit>.zip` contains ALynx, tested with vamos.
- `ALynx-PPC-<commit>.zip` contains ALynxPPC in ALynx-WOS, tested with Unicorn.
- `ALynx-Source-<commit>.zip` contains the tracked sources for the same commit.

The PPC job caches the installed StormGCC compiler, both assemblers
and vlink by toolchain revision, runner architecture and Ubuntu version.
A cold build takes longer. The job verifies the SDK checksums each run.
SAS/C remains a local target. CI neither builds nor packages the SAS/C
Workbench project.

For a quick offline test, unpack the browser ZIP and run
`ALynx Tests/TestDisplay.html` from its drawer. See the
[2.9.3 build and test instructions](ports/lynx-2.9.3/README.md) for Linux and WSL.
The [porting notes](ports/lynx-2.9.3/portingnotes.md) cover the core upgrade.

The [SAS/C 6.58 project](ports/lynx-2.9.3/sasc/README.md) builds a separate
68000 offline viewer. See the [WinUAE results and GCC comparison](ports/lynx-2.9.3/sasc/results.md).

The [classic build](GCC-BUILD.md) uses `Makefile.gcc` and the earlier core with
HTML and character tables from Lynx 2.5 (02.05.1996).

## Credits and licenses

ALynx 2 was revived and updated by Leif Oppermann.

- **Lynx 2.9.3** (26.05.2026) by Thomas E. Dickey and the lynx-dev community.
- **ALynx 1.33** (03.02.1996), Peter Marquardt's Amiga port of **Lynx 2.4-FM**
  (30.01.1996), developed by Foteos Macrides and Lynx contributors.
- **Original Lynx** by Lou Montulli, Michael Grobe and Charles Rezac
  at the University of Kansas.

See [version history](version.md), [licenses](LICENSES.md) and [COPYING](COPYING).
