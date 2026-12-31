# ALynx Bench 0.1 · A4000 · 2026-12-31

[Download the HTML report](./ALynx-Bench-0.1-A4000-Auswertung.html?raw=true) · [Download the data archive](./ALynx-Bench-0.1-A4000-Messdaten.zip?raw=true) · [SHA-256 checksums](./SHA256SUMS)

Open the German HTML report locally. The ZIP includes the same report, six original CSV files, derived comparisons, a Python analysis script and separate emulator observations.

## Hardware results

All three builds ran on the same Amiga 4000 with a CyberStormPPC. Both 68k binaries ran on the 68060. The display was a dedicated PAL HiRes screen with 640 × 256 pixels, eight colours and 27 visible document rows. The benchmark copied five local documents to RAM: before timing.

| Build | CSV build ID | Quick · 1 round | All · 5 rounds |
|---|---|---:|---:|
| 68000 | GCC-6d89839 | 19.59 s | 94.59 s |
| 68060 | GCC-6d89839 | 18.75 s | 94.59 s |
| PPC | WOS-Batch-T2 | 12.38 s | 62.14 s |

These are measured totals from `elapsed_us`. The report also shows per-phase means after discarding one fastest and one slowest observation out of five. The Markdown parser is timed inside the Markdown load phase. Avoid adding it twice.

**Timing caveat.** The individual measurements using `CurrentTime()` cluster at multiples of about 120 ms on this system. A zero value can mask a short operation. Emulator call counts and hypothetical optimizations are separate from hardware timings.

## Build provenance

The [68k source base](https://github.com/leifo/alynx2/commit/6d898392be9a3d0dd91665bfe9ae2c1260bd74c8) and the [WarpOS Test 1 base](https://github.com/leifo/alynx2/commit/cdfc3ec29d387fd09ec4bb2682e54ce1a05a4e56) predate the benchmark changes. The PPC build also includes the Test 2 batch renderer. The executable hashes below identify the files in the original 0.1 test package.

| Executable | SHA-256 |
|---|---|
| ALynx000 | `2b86a757a09156c31de9148c394c6b491f3ef10d8a23c1b4d6d11e4bc596e14d` |
| ALynx060 | `ba3554790b2b99a5f73bbc99e7d1dd8f56a5a535f8b2cf8f3d1b9d49425cf246` |
| ALynxPPC | `ac13ab384d79e684fd7eeeece38563f651aebfdf00f1761b07b02605f38854cd` |
