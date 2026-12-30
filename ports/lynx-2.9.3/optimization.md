# ALynx 2 on the 68000: balancing size and HTML rendering speed

The default [Lynx 2.9.3 build](build.sh) compiles five modules for speed
and the rest for size. Compared with compiling everything at `-O2`, the
test binary saved **178 KiB on disk** and **162 KiB of peak RAM** on a page
with 900 links. That page took 0.46% more emulated CPU cycles. The Lynx
User's Guide took 0.01% more, within the variation between runs.

These measurements are from 30 December 2026 on the
[68000 NComm branch at d40d438](https://github.com/leifo/alynx2/commit/d40d4380217748a319d9eb10853d1fef0008e106).
The earlier libnix browser built by the top-level `Makefile.gcc` retains
its own settings.

For the separate offline executable comparison and WinUAE HTChunk
timings, see [SAS/C Test 11](sasc/results.md). That experiment uses a
different module list and uniform GCC optimisation levels without LTO.

## Where the time goes

We sampled the emulated program counter at intervals of roughly 2,800 to
5,700 cycles and mapped addresses to object files using a linker map from
the plain `-Os` build. The percentages below are shares of all samples,
including startup, library calls and output.

| Module | Work performed | 900 links | User's Guide |
| --- | --- | ---: | ---: |
| `SGML.c` | Read markup, attributes and entities | 29.8% | 30.1% |
| `HTML.c` | Apply element semantics and emit text | 9.0% | 13.8% |
| `GridText.c` | Lay out text, wrap lines and position links | 17.7% | 23.7% |
| `UCAux.c` | Decode UTF-8 and handle character conversion | 4.2% | < 0.1% |
| `HTChunk.c` | Accumulate characters in growable buffers | 0.9% | 0.5% |

The first three modules account for about 57–68% of the samples. Adding
`UCAux.c` and `HTChunk.c` cost just 952 bytes in the build without LTO and
roughly halved the remaining cycle penalty on the 900-link page.

## Build settings

| Code | Compiler settings |
| --- | --- |
| `src/HTML.c`, `src/GridText.c`, `src/UCAux.c`, `WWW/Library/Implementation/SGML.c` and `HTChunk.c` | `-O2`, outside link-time optimization (LTO) |
| `native_network.c`, `native_io.c` and the complete `libcurses-alynx.a` including Intuition | `-Os`, outside LTO |
| Remaining browser code, including MD4C | `-Os -flto` |
| Final link | `-Os -flto=<jobs>` with the clib2 runtime and 68000 target |

GNU make applies the overrides in the generated subdirectory makefiles.
The libwww archive uses GCC's `gcc-ar` and `gcc-ranlib` wrappers so the
linker can read the LTO objects. Keeping the five ordinary objects outside
LTO preserves their individual optimization level at the final link.

### Why some Amiga modules stay outside LTO

- `native_network.c` registers `NativeNetworkClose` through an assembly
  entry in `___EXIT_LIST__`. Full LTO produced an incorrect address and
  the program could crash on exit, even after printing `-version`.
- `native_io.c` holds the AmigaDOS `$VER:` string. Full LTO dropped it.
  [smoke.py](smoke.py) checks for the tag in the packaged binary.
- With `-O2` and LTO still active on the Intuition/Curses code, portions
  of the Markdown page were missing under AROS. Keeping that archive
  outside LTO restored the reference display. The exact cause is open.

## Measurements

CPU columns give the change in median emulated cycles relative to `-O2`.
Lower is better. Peak RAM is for the 900-link page. All sizes are in KiB.

| Build | Stripped binary | Peak RAM | 50 links | 900 links | User's Guide |
| --- | ---: | ---: | ---: | ---: | ---: |
| `-O2` | 1,470.4 | 2,145.6 | baseline | baseline | baseline |
| `-Os` | 1,285.6 | 1,981.0 | +3.18% | +6.12% | +5.26% |
| `-Os` with selective LTO | 1,240.3 | 1,937.5 | +0.58% | +4.16% | +2.68% |
| Three modules at `-O2`, rest at `-Os` (one run) | 1,327.7 | 2,018.1 | +0.44% | +1.35% | +0.22% |
| Five modules at `-O2`, rest at `-Os` | 1,328.6 | 2,019.0 | +0.03% | +0.63% | +0.11% |
| **Five modules at `-O2`, rest at `-Os` with selective LTO** | **1,292.5** | **1,983.5** | **−1.33%** | **+0.46%** | **+0.01%** |

### Repeating the comparison

Use AmigaPorts GCC 16.2-rc28, clib2, amitools 0.11.0 and machine68k
0.5.3. Run each executable under vamos with a 68000, 8 MiB RAM, a 64 KiB
initial Shell stack and `bsdsocket.library` disabled. Use the same volume
and file names across builds. The third input is the packaged
`lynx_help/Lynx_users_guide.html` (211,546 bytes), copied to `guide.html`.
The two synthetic pages can be generated with Python 3.

```python
from pathlib import Path

end = '<p>End of ALynx memory test</p></body></html>'
small = '<html><head><title>Memory test</title></head><body><h1>ALynx</h1>\n'
small += ''.join(f'<p>AmigaOS 3.0 and <a href="part{i}.html">ALynx 2</a>. '
                 'A local HTML page for the RAM test.</p>\n' for i in range(50))
big = '<html><head><title>Size benchmark</title></head><body>'
big += '\n'.join(f'<h3>Section {i}</h3><p>Some text, <em>emphasis</em> and a '
                 f'<a href="file{i}.html">linked document</a>.</p>' for i in range(900))
Path('small.html').write_bytes((small + end + '\n').encode('ascii'))
Path('big.html').write_bytes((big + end).encode('ascii'))
```

Run from the unpacked distribution with each input in turn.

```sh
vamos -C 68000 -m 8192 -s 64 -V "TEST:$PWD" -a PROGDIR:TEST: -a T:TEST: \
  -O bsdsocket.library=mode:off -- TEST:ALynx -dump -nolist file://localhost/TEST/big.html
```

The command produces the text for comparison. To collect the measurements,
record the change in `Runtime.cycles_run` across `Runtime.start` and track
the maximum decrease in the vamos allocator's `free_bytes` from just before
process creation. Use three runs per page with sampling disabled and compare
stdout byte for byte. The baseline medians were 49,090,786, 572,542,572 and
1,047,345,808 cycles in order of increasing input size.

Both five-module builds passed the offline, HTTP, XFD and AmiSSL tests on
the emulated CPUs. The HTML and Markdown reference screens also matched
pixel for pixel in FS-UAE with AROS and the NComm ANSI palette.

The cycle counts cover startup, local file processing, text output and
exit. Network latency, interactive scrolling and Intuition drawing speed
remain unmeasured. Peak RAM excludes the rest of AmigaOS and the display.
Test on AmigaOS 3 and physical hardware before inferring minimum RAM or
real-world speed from these numbers.
