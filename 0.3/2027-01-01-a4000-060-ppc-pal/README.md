# ALynx Bench 0.3 · A4000 · 2027-01-01

[Interactive HTML report](./ALynx-Bench-0.3-A4000-SASC.html?raw=true) · [Eight original A4000 CSVs](./alynx-bench-0.3-a4000-results.zip?raw=true) · [SAS/C on A4000](./ALynx03-SASC-5-bf85cf69-A4.csv) · [SAS/C on WinUAE](./ALynx03-SASC-5-96664f86-Em.csv) · [SHA-256 checksums](./SHA256SUMS)

Open the German HTML report locally to compare two builds across all 51 measurement groups. It includes the reported 1,290,524-byte size of ALynxLocal. The original eight-build ZIP and both SAS/C files retain their uploaded names and contents.

## Recommended build profiles

Use one 68k build and one WarpOS build for future distributions. These are recommendations based on the local document workload. This results branch does not change the browser or CI.

| Setting | ALynx | ALynxPPC |
|---|---|---|
| Compiler | m68k-amigaos-gcc 16.2.1b, clib2 | powerpc-unknown-warpos-gcc 16.2.0 from [StormGCC](https://github.com/leifo/stormgcc/tree/fb78a5caba984ad088494024363abd7c9158bfcc/warpos16) |
| CPU | `-m68000 -msoft-float`, no hardware FPU required by the browser | `-mcpu=604`, WarpOS with the batched 68k renderer |
| Arithmetic | INT1 fixed-point path, `ALYNX_INTEGER=1` | Native PPC arithmetic |
| Optimisation | `-Os` with selective LTO, exceptions below | `-O2` without LTO |
| Sequential local files | 16 KiB per buffered stream | 32 KiB per buffered stream |
| AmigaGuide | Local byte position counter | Local byte position counter |

For 68k select `ALYNX_CPU=68000`. Keep the [tested 68k build rules](https://github.com/leifo/alynx2/blob/c7bcca8dd20585014a690e76ce30bf4c92c5a170/ports/lynx-2.9.3/build.sh). Compile HTML, GridText, UCAux, SGML and HTChunk at `-O2` without LTO. Keep the Intuition/Curses UI, version tag and network exit hook outside LTO. The remaining eligible core objects use `-Os -flto`. The 68000 executable can enable HTTPS at runtime on a 68020 or newer with AmiSSL. External libraries have their own requirements.

For PPC use the [GCC16-O2 profile](https://github.com/leifo/alynx2/blob/c7bcca8dd20585014a690e76ce30bf4c92c5a170/ports/lynx-2.9.3/bench03/ppc/build.sh). The WarpOS benchmark is an offline reader. Check networking and HTTPS separately before a browser release.

Keep parser and network blocks at 4 KiB. Only sequential local file buffering differs between the two profiles. The benchmark measures direct AmigaDOS reads from RAM. The regular reader requests its buffer via `setvbuf`. Test other media separately.

## Five-round hardware results

All nine programs ran on the same A4000 with a 68060 and CyberStormPPC. Exec 46, AttnFlags `0x80ff`, PAL 640 × 256, eight colours, 77 × 28 characters, 27 document rows, ReadEClock at 709,379 Hz.

| Executable | CSV build | CSV file | Total · s | Per round · s | File · bytes |
|---|---|---|---:|---:|---:|
| ALynx000 | `GCC16-INT` | `ALynx03-68000-5-1dc6dd37.csv` | 226.014 | 45.203 | 1,328,788 |
| ALynx020 | `GCC16-INT` | `ALynx03-68020-5-17e8bfe2.csv` | 226.324 | 45.265 | 1,314,716 |
| ALynx060 | `GCC16-INT` | `ALynx03-68060-5-2132fd4a.csv` | 226.140 | 45.228 | 1,322,440 |
| ALynxFP | `GCC16-FLOAT` | `ALynx03-68000-5-3b5b8b41.csv` | 233.381 | 46.676 | 1,343,692 |
| ALynxLocal | `SASC658-68000-IEEE` | `ALynx03-SASC-5-bf85cf69-A4.csv` | 260.561 | 52.112 | 1,290,524 |
| ALynxPPC | `GCC16-O2` | `ALynx03-PPC-5-35117f62.csv` | 90.784 | 18.157 | 1,591,744 |
| ALynxP2L | `GCC16-O2-LTO` | `ALynx03-PPC-5-49d4a154.csv` | 89.844 | 17.969 | 1,761,044 |
| ALynxPsL | `GCC16-Os-LTO` | `ALynx03-PPC-5-4d8ff22d.csv` | 93.367 | 18.673 | 1,346,588 |
| ALynxOld | `Storm295-O1` | `ALynx03-PPC-5-425a0fc0.csv` | 99.266 | 19.853 | 1,555,028 |

The total is the single `elapsed_us` value repeated in each CSV, counted once. It includes all buffer sizes, both Guide paths and benchmark housekeeping. Per-round time is the total divided by five. The report also shows a calculated workload using only the selected profiles. File size measures the executable on disk. Memory usage was not measured.

## Why these settings

- **68k.** The three integer builds finished within 0.14% of one another. Keep the 020 and 060 builds for testing. A single 000 release covers the broadest CPU range. The 020 and 060 results describe instruction selection on a physical 060. Native 020 and LC060 testing remains useful.
- **SAS/C.** Preserve SC14a as a native development and comparison option. SAS/C 6.58 with `CPU=68000`, `OPTIMIZE` and `MATH=IEEE` took 15.29% longer overall than GCC 000 INT and 11.65% longer than GCC 000 Float. Five fresh Guide node changes took 656 ms versus 955 ms for GCC 000 INT. ALynxLocal is an offline build. The runtime, arithmetic and feature set also differ.
- **WarpOS.** GCC 16.2 at `-O2` cut total time by 8.55% versus StormGCC 2.95.2 at `-O1`. Adding LTO to `-O2` saved another 1.04% at a cost of 165 KiB. `-Os -flto` saved 239 KiB against plain `-O2` but took 2.85% longer. Keep plain `-O2` for the balance of speed, size and link simplicity.

### Local file reads

Sum of the trimmed load and layout times in milliseconds for HTML, text, Markdown and AutoDocs. Each group discards one fastest and one slowest observation and averages the other three.

| Selected build | 4 KiB | 16 KiB | 32 KiB | Time saved from 16 to 32 KiB |
|---|---:|---:|---:|---:|
| ALynx000 | 12,189.5 | 12,118.2 | 12,087.9 | 0.25% |
| ALynxPPC | 2,487.6 | 2,250.1 | 2,192.1 | 2.58% |

The larger PPC buffer is worthwhile for this workload. On 68k the small gain favours saving 16 KiB per stream. Use the local Guide counter on both platforms. With GCC PPC `-O2`, five fresh node changes dropped from 3,724 ms to 512 ms. The Guide uses its own FILE reader.

## WinUAE control

The separate SAS/C run under WinUAE took 7.037 s for five rounds. Exec 40 and AttnFlags `0x8017` identify the emulator configuration in this series. The display, EClock frequency and all 51 groups matched the hardware workload. Use this file for functional checks only. It is excluded from all hardware comparisons.

## Verification and provenance

- [Benchmark source and method](https://github.com/leifo/alynx2/tree/c7bcca8dd20585014a690e76ce30bf4c92c5a170/ports/lynx-2.9.3/bench03) · [SC14a ExecBase fix](https://github.com/leifo/alynx2/commit/6ea39778542e6352cf628b868bdc3bdad67a9728)
- All ten CSV files passed the kit's `Source/CheckCSV.py` with the original five documents. The report matches 2,550 raw timings and 510 trimmed means, including the WinUAE control. The Markdown parser timing is a subset of load and layout.
- Run `sha256sum -c SHA256SUMS` in this directory before extracting the ZIP. To repeat the measurement checks, unpack the eight CSVs here and run `python3 /path/to/ALynx-Bench/Source/CheckCSV.py *.csv` with the kit's Docs directory beside Source.
- The eight executable hashes below were verified against the original kit manifest. The CSVs contain no binary hashes. Only the size of the locally built SAS/C executable was supplied.

| Test package executable | SHA-256 |
|---|---|
| ALynx000 | `70199a9473611e8dd99206461bb692f3c2b6949fa8e055596bcd0ecc33481895` |
| ALynx020 | `1bf6ad8cfcb839c87f100ce62520bb67cc51a746c43054a00fda7be96645bf74` |
| ALynx060 | `dfde49e6a9ff1773ae6d6b834881065dc7312fce23d566cd25f4351f6bc6bbfb` |
| ALynxFP | `36d81295c246b98fb0d85a00b45e40881e448746978891b9785e067a1588eba3` |
| ALynxPPC | `fb206682d69525f7c8db2bcc4ef4f8b0dd774423fda7e7ac5fead1754e3fbdad` |
| ALynxP2L | `0919d61d181af2f8dd4f45df012e035e88415f713f2e92859e01bfe911e7b431` |
| ALynxPsL | `271d779b168ecba6bf0f78121ba9232ebee3fbe817e2b7d9522199dc76641596` |
| ALynxOld | `1b9c535bf3bf43d266a0e4d7c0578553552d2521b14a4d6ef6db7c9f85ad38f4` |
