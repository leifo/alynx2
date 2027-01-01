# ALynx Bench 0.2 · A4000 · 2027-01-01

[Full five-round report](./ALynx-Bench-0.2-INT1-RunAll.html?raw=true) · [Original CSV archive](./ALynx-Bench-0.2-A4000-RunAll.zip?raw=true) · [INT1 CSV archive](./ALynx-Bench-0.2-INT1-68k-RunAll.zip?raw=true) · [SHA-256 checksums](./SHA256SUMS)

Open the German HTML report locally. It covers the full RunAll series for all three original builds and the full RunInt series for the two integer builds. Both 68k instruction sets ran on the same physical 68060. The PPC reference is the WarpOS Test 2 batch renderer with the HTString change.

## Measured times

| CSV target | Build ID | Full five-round CSV | Total · s | Per round · s | Quick · s |
|---|---|---|---:|---:|---:|
| 68000 | `GCC-6d89839` | `ALynx02-68000-5-20047293.csv` | 229.631 | 45.926 | 46.975 |
| 68000 | `GCC-6d89839-INT1` | `ALynxI2-68000-5-549a1264.csv` | 241.516 | 48.303 | 45.081 |
| 68060 | `GCC-6d89839` | `ALynx02-68060-5-3a02aa9d.csv` | 226.512 | 45.302 | 45.549 |
| 68060 | `GCC-6d89839-INT1` | `ALynxI2-68060-5-6e1b9c4d.csv` | 224.958 | 44.992 | 44.765 |
| PPC | `WOS-Batch-T2-HTString` | `ALynx02-PPC-5-34349c3e.csv` | 100.059 | 20.012 | 20.065 |

The total is the single `elapsed_us` value repeated in each full CSV. Dividing by five gives the per-round time. Quick is a separate one-round run. Compared with the corresponding original five-round total, INT1 took 5.18% longer for 68000 code and 0.69% less time for 68060 code.

## Measurement and validation

- PAL 640 × 256, eight colours, 77 × 28 characters, 27 document rows. The benchmark used five local documents in RAM and `ReadEClock` at 709,379 Hz.
- Each full CSV contains 51 groups of five timed samples. Round 0 records each group's trimmed mean after removing one fastest and one slowest observation. The Markdown parser is also timed inside the load phase.
- All ten CSV files passed the 0.2 kit's `Source/CheckCSV.py`. The report's individual values match 1,275 full-run measurements, 255 trimmed means and 255 quick measurements.
- The archives retain the original bytes and CSV filenames. The INT1 archive is the later upload with both five-round files. The earlier quick-only report is superseded.

## Test package binaries

| Executable | SHA-256 |
|---|---|
| ALynx000 | `59df29032170527fb7844214c0c0aa302b9e4a74560299e11bdb0364f02895c8` |
| ALynx060 | `e3fe34d3e99b61a995523af86cda248f6fbc3728f78e2ced108ce22282c93e74` |
| ALynxPPC | `e467c369dfe56b53e60364bf85296f6a91259895c9540b213da3179c54b033a7` |
| INT000 | `1a65f1c04482c28667c41a53cff5a0752630e8019d686a645f91f278512463fd` |
| INT060 | `154906dfaf9184fac4850bc87fa59608132432f61b8eed775d04cee8167c73ed` |
