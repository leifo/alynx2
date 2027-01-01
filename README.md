# ALynx benchmark results

Hardware measurements for [ALynx 2](https://github.com/leifo/alynx2/tree/main). Each directory preserves a single measurement session. Times are comparable within a session. Check the timer, workload and display mode before comparing different versions.

| Date | Benchmark | Hardware | Display | Builds |
|---|---|---|---|---|
| [2027-01-01](0.3/2027-01-01-a4000-060-ppc-pal/) | 0.3 | A4000 · CyberStormPPC | PAL 640 × 256 · 8 colours | 9 builds including SAS/C 6.58 and WarpOS GCC 16.2, plus a separate WinUAE check |
| [2027-01-01](0.2/2027-01-01-a4000-060-ppc-pal/) | 0.2 | A4000 · CyberStormPPC | PAL 640 × 256 · 8 colours | 68000, 68060, WarpOS PPC Batch, INT1 on both 68k builds |
| [2026-12-31](0.1/2026-12-31-a4000-060-ppc-pal/) | 0.1 | A4000 · CyberStormPPC | PAL 640 × 256 · 8 colours | 68000, 68060, WarpOS PPC Batch |

Add new sessions under `<benchmark-version>/<date>-<machine>-<display>/`. Preserve the original reports and raw data when adding later measurements.


## Recommended build profiles after Bench 0.3

| Release | Compiler and CPU | Optimisation | Local file buffer |
|---|---|---|---:|
| ALynx | m68k-amigaos-gcc 16.2.1b · 68000+ | INT1, soft float, `-Os` with selective LTO and five `-O2` modules | 16 KiB |
| ALynxPPC | GCC 16.2.0 · WarpOS PPC 604 | `-O2` without LTO, batched 68k display | 32 KiB |

Keep the local AmigaGuide position counter on both targets. [Build flags, evidence and limits](0.3/2027-01-01-a4000-060-ppc-pal/#recommended-build-profiles) cover the two proposed distributions and the additional test profiles.
