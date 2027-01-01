# ALynx 2

**Back to the roots. Back on the web.**

ALynx 2 is a native text-mode web browser for AmigaOS 3.0+ (68000+).
This branch pairs **Lynx 2.9.3** with an Intuition interface that runs
in a Workbench window, on its own screen or on a public screen.

Read local HTML, Markdown, AmigaGuide and AutoDoc files offline. HTTP
uses bsdsocket.library. The same executable enables HTTPS automatically
on a 68020 or newer with AmiSSL 6.2. On a 68000 or 68010 the default
HTTPS homepage gives way to local help. Fast RAM is recommended.

## Distribution profiles

| Program | Target | Compiler | Local file buffer |
| --- | --- | --- | ---: |
| ALynx | 68000+ with INT1, no hardware FPU required | Amiga GCC 16.2.1b, clib2, `-Os`, selective LTO and five `-O2` units | 16 KiB |
| ALynxPPC | WarpOS PPC 604, batched 68k drawing | StormGCC 16.2.0, `-O2` without LTO | 32 KiB |

The HTTPS support above applies to **ALynx**. **ALynxPPC** reads local
files and supports plain HTTP over IPv4. It has no TLS or FTP support.
Both use a local AmigaGuide position counter and 4 KiB parser and socket blocks.

With the [68k](ports/lynx-2.9.3/README.md#reader-and-arithmetic-profiles)
and [PPC](ports/lynx-2.9.3/warpos/README.md) toolchains installed, run
`bash ports/lynx-2.9.3/release.sh all` for two separate ZIPs. Pass
`ALynx` or `ALynxPPC` for a single target with just its own toolchain.
The other CPU, compiler and arithmetic variants stay in the
[Bench 0.3 matrix](ports/lynx-2.9.3/bench03/README.md).
See the [A4000 results and rationale](https://github.com/leifo/alynx2/tree/5b39b4dcea8433f8146a1286f785eeea38451b5f/0.3/2027-01-01-a4000-060-ppc-pal).

## Build and test

Run the [local Unity Fixture, fff and pytest suite](tests/README.md) with
`python3 -m pytest -q` after installing `tests/requirements.txt`.
The [reusable test kit](tests/kit/README.md) also supports Amiga 68000,
68020, 68060 and WarpOS PPC cross-builds.

[GitHub Actions](https://github.com/leifo/alynx2/actions/workflows/amiga-build.yml)
builds and tests the 68k browser on every branch push. Use **Run workflow** to rebuild a
branch manually. Each successful run keeps two ZIPs under **Artifacts**
for 30 days.

- `ALynx-2-*.zip` contains the browser and runtime files. See **About ALynx 2**
  or `BUILD.txt` for the commit and build date.
- `ALynx2-Source-<commit>.zip` contains the matching repository sources.

For a quick offline test, unpack the browser ZIP and run
`ALynx TestDisplay.html` from its drawer. See the
[2.9.3 build and test instructions](ports/lynx-2.9.3/README.md) for Linux and WSL.
The [porting notes](ports/lynx-2.9.3/portingnotes.md) cover the core upgrade.

The [SAS/C 6.58 project](ports/lynx-2.9.3/sasc/README.md) builds a separate
68000 offline viewer. See the [WinUAE results and GCC comparison](ports/lynx-2.9.3/sasc/results.md).

The [classic build](GCC-BUILD.md) uses `Makefile.gcc` and the earlier core with
HTML and character tables from Lynx 2.5 (02.05.1996).

## Credits and licenses

ALynx 2 was revived and modernised by Leif Oppermann.

- **Lynx 2.9.3** (26.05.2026) by Thomas E. Dickey and the lynx-dev community.
- **ALynx 1.33** (03.02.1996), Peter Marquardt's Amiga port of **Lynx 2.4-FM**
  (30.01.1996), developed by Foteos Macrides and Lynx contributors.
- **Original Lynx** by Lou Montulli, Michael Grobe and Charles Rezac
  at the University of Kansas.

See [version history](version.md), [licenses](LICENSES.md) and [COPYING](COPYING).
