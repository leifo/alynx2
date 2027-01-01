# ALynx Bench 0.3

Local document benchmark for Lynx 2.9.3 with the native ALynx UI.
This branch combines the INT1 and reader work (`db51512`) with the
SAS/C Workbench project (`6407fc4`). Its default WarpOS **benchmark**
compiler is [GCC 16.2.0 from StormGCC](https://github.com/leifo/stormgcc/tree/fb78a5caba984ad088494024363abd7c9158bfcc/warpos16).
Regular GitHub Actions still builds the standard 68k distribution.
The benchmark is opt-in. [release.sh](../release.sh) builds the two
uninstrumented browsers. The regular WarpOS HTTP build and the offline
measurements share [compiler and renderer code](../warpos/compile.sh).

The [vbcc comparison](../vbcc/README.md) adds two experimental offline
readers and paired GCC controls.

## Comparison matrix

| Program | CSV target | CSV build | Bytes in initial kit |
| --- | --- | --- | ---: |
| ALynx000 | 68000 | GCC16-INT | 1328788 |
| ALynx020 | 68020 | GCC16-INT | 1314716 |
| ALynx060 | 68060 | GCC16-INT | 1322440 |
| ALynxFP | 68000 | GCC16-FLOAT | 1343692 |
| ALynxPPC | PPC | GCC16-O2 | 1591744 |
| ALynxP2L | PPC | GCC16-O2-LTO | 1761044 |
| ALynxPsL | PPC | GCC16-Os-LTO | 1346588 |
| ALynxOld | PPC | Storm295-O1 | 1555028 |
| ALynxLocal | SASC | SASC658-68000-IEEE | Build on Amiga |

The first four use m68k-amigaos-gcc 16.2.1b with clib2 and
`-msoft-float`. The first three use fixed-point arithmetic and have no
IEEE library names in the binary. The fourth keeps the former arithmetic
as a control. External libraries such as AmiSSL can have separate math
dependencies. All tests are offline. Keep the 020 and 060 builds as
benchmark controls. A 020 executable running on a 060 does
not measure the performance of a physical 020.

The WarpOS targets use the same local reader, PPC 604 target and
batched 68k renderer. The old 2.95.2 compiler uses the earlier formatter
adaptation. The GCC 16.2 profiles use its stdarg implementation.
The old and new builds also differ in optimization level. Use the three
GCC 16.2 variants to measure the effect of LTO and size optimization.
The LTO link uses the GCC plugin, retains the timer base within r2 reach,
then passes native PPC code to vlink.

Test 14 uses Test 13's offline SAS/C 6.58 project, 68000 and MATH=IEEE.
The current integer patch needs wide intermediates unavailable in SAS/C.
Compare against ALynxFP as well as ALynx000. Compiler, runtime, arithmetic
and browser features differ, so this measures whole builds. For the
reference results leave SCOPTIONS unchanged.

## Running on AmigaOS 3

See [ReadMe.amiga](ReadMe.amiga) for all scripts and counters. Start
in the extracted ALynx-Bench drawer on the A4000/060 with WarpOS.

    Execute QuickAll
    Execute RunAll

Each runs eight programs, plus ALynxLocal if copied into that drawer.
Use Quick68k and Run68k on a 060 without WarpOS. Choose Quick000 or
Quick020 on older CPUs. Esc cancels. Save RAM:ALynx03-*.csv before
rebooting. Keep the SHA256SUMS manifest with the data. Record CPU,
clock, RAM, OS, WarpOS version and display configuration. Keep the same
screen in front and avoid background I/O.

For a separate native build, unpack ALynxSC14 into a fresh drawer,
double-click Setup-SASC and Build or use the following in that drawer.

    Stack 262144
    smake local
    Execute QuickSC
    Execute RunSC

The `smake compare` microbenchmark only measures HTChunk. Run the scripts
above for the full document workload. Use either the separate scripts
or the optional ninth entry in RunAll to avoid duplicating a run.

## Measurement rules

The five private 0.2 documents, their lengths and CRCs, 4/16/32 KiB RAM
reads, ftell/local Guide variants and rotating profile order stay fixed.
The regular reader defaults are 16 KiB for 68k and 32 KiB for PPC.
The controlled benchmark uses direct DOS reads and 4 KiB parser blocks.
Guide tests use the FILE reader. Each group records load, paint or
navigation work. The Markdown submeasurement overlaps load time.
Quick gives 51 rows. Run gives five rounds plus 51 trimmed means
(306 data rows). A single `-benchbuf 16` gives 33 or 198 data rows.

Group by target, build, test, profile and metric. Count elapsed_us once
per file. Compare timings only for matching hardware, raster, columns,
rows, view_rows and clock rate. AROS and the simulated PPC environment
can expose different row counts. Use them only for functional checks.

    python3 Source/CheckCSV.py /path/to/ALynx03-*.csv

This checks raw samples, means, clock conversion, fixture integrity,
actions, layout counts, profile rotation, read counts, Guide operations
and PPC paint batches. Keep quick and five-round measurements separate.

## Rebuilding from the repository root

Follow the [68k build instructions](../README.md). Use absolute paths
without spaces and a new output root. FIXTURES points to an unpacked
personal Bench 0.2 kit with Docs, Notices and lynx.cfg. Check input hashes
against [fixtures.sha256](fixtures.sha256). SDK documentation and private
fixtures stay out of public packages.

    P=ports/lynx-2.9.3
    B="$PWD/build-gcc/bench03"
    mkdir -p "$B"
    for cpu in 68000 68020 68060; do
        ALYNX_BENCH=1 ALYNX_INTEGER=1 ALYNX_CPU=$cpu sh "$P/build.sh" "$B/$cpu" || exit 1
    done
    ALYNX_BENCH=1 ALYNX_INTEGER=0 ALYNX_CPU=68000 sh "$P/build.sh" "$B/float"
    ALYNX_BENCH=0 ALYNX_INTEGER=0 ALYNX_CPU=68000 sh "$P/build.sh" "$B/sc"
    python3 "$P/sasc/prepare.py" "$B"/sc/work.* "$B/ALynxSC14" --references --benchmark-kit "$FIXTURES"

For PPC, use the [WarpOS prerequisites](../warpos/README.md), including
NDK, WOS, STORM_CC1, both vasm binaries and vlink. Export STORM pointing
to the StormGCC checkout above. Build its LTO-capable compiler, add the
powerpc-linux-gnu binutils to PATH and set WARP_CC if installed outside
the default build-warpos16/install directory. Use fresh output directories.

    export DOWNLOADS="$B/68000/downloads"
    for profile in GCC16-O2 GCC16-O2-LTO GCC16-Os-LTO Storm295-O1; do
        bash "$P/bench03/ppc/build.sh" "$profile" "$B/$profile" || exit 1
    done
    python3 -B "$P/bench03/kit.py" "$B" "$FIXTURES" "$B/ALynx-Bench-0.3-A4000"

## Evidence and open checks

* [0.2 hardware data](https://github.com/leifo/alynx2/tree/e7c61dcb583423120612868d98fd642c5638f199/0.2/2027-01-01-a4000-060-ppc-pal)
  recorded 241.516 s for 000 INT1, 224.958 s for 060 INT1 and 100.059 s
  for WarpOS across five rounds.
* [0.3 hardware data](https://github.com/leifo/alynx2/tree/5b39b4dcea8433f8146a1286f785eeea38451b5f/0.3/2027-01-01-a4000-060-ppc-pal)
  includes all nine builds. The three integer builds finished within
  0.14% on the 060. PPC O2-LTO saved 1.04% over O2 at a cost of 165 KiB.
  These measurements informed the two distribution profiles.
* Separate A4000 HTChunk runs on 1 January 2027, microseconds per
  10,000 records, were 280125 / 282250 / 282250 for BenchSC,
  173333 / 175000 / 173333 for GCC O2 and 189090 / 189090 / 189090
  for GCC Os. The different timing resolutions limit precision.
* Local verification includes 110 [regression tests](../../../tests/README.md),
  68k browser smoke tests and AROS/FS-UAE benchmark runs. The PPC
  binaries completed quick runs in a PPC/68k harness with simulated OS,
  graphics and clock calls. These do not establish native timings.
* The 167 staged SAS/C modules passed a GCC C90 compile and link check.
  A GCC substitute ran the local benchmark under AROS. It cannot verify
  the SAS/C pragmas, IEEE runtime or SLink. SC14a subsequently completed five rounds on the A4000.
* AROS reported an unfreed signal 0x10000 after the full GCC browser,
  including an uninstrumented -version control. This remains open.
  Verify on AmigaOS, including an LC060 without a hardware FPU.
