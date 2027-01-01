# Why ALynx ships as one 68k executable

If you own an accelerated Amiga, you might look for an ALynx020 or
ALynx060 in the archive. We built both. Then we ran them on an
Amiga 4000 with a 68060 and a CyberStormPPC.

The 68000 build finished first, by less than a third of a second
in nearly four minutes. We called it a tie.

## One machine, three builds

On 1 January 2027 we ran ALynx Bench 0.3 on that A4000 in PAL High Res,
640 x 256, with eight colours. Each build ran five rounds of local
HTML, plain text, Markdown, AutoDoc and AmigaGuide tests. The totals
include loading, layout, drawing, scrolling and benchmark overhead.

| GCC 16.2 integer build | Five rounds |
| --- | ---: |
| 68000 | 226.014 s |
| 68020 | 226.324 s |
| 68060 | 226.140 s |

The spread was just 0.14%. These are three instruction sets running
on the same 68060. A stock A500 will of course take longer. The test
used local documents and tells us nothing about HTTPS speed.

So we ship one 68k executable. It uses integer arithmetic for tasks
such as ranking content types and timing messages. The browser needs
no hardware FPU, including on an LC060. HTTPS still needs a 68020 or
later and AmiSSL, which has its own library requirements.

## Did we try SAS/C?

Peter Marquardt built the original Amiga port with SAS/C. Almost
31 years later we used SAS/C 6.58 to build a working offline reader
around Lynx 2.9.3. We also tried vbcc on both processors.

SAS/C took 260.561 seconds for five rounds, about 15% longer than
the 68000 GCC build. But try reading a manual. Five fresh AmigaGuide
node changes took 656 ms with SAS/C and 955 ms with GCC. The old
compiler still had a trick or two up its sleeve.

In a separate paired test, the vbcc builds took 44% longer on 68k
and 34% longer on PPC than their GCC counterparts. Over 95% of each
gap came from loading and laying out documents. On PPC, the time
spent drawing the first screen differed by just 89 ms in five rounds.
The builds also differ in runtime libraries and features, particularly
on 68k. These results apply to ALynx.

## Where did the memory go?

We used a separate emulated 68000 test to find out which parts of
the browser deserved extra space. We compiled five busy modules at
`-O2` for speed and most of the rest at `-Os` for size. The five
were HTML, GridText, UCAux, SGML and HTChunk.

With selective link-time optimisation (LTO), the test executable
saved 178 KiB on disk compared with using `-O2` throughout. On a
page with 900 links it saved 162 KiB of peak RAM at a cost of
0.46% more emulated CPU cycles.

Full LTO once removed the AmigaDOS version string. The program
still ran, but the Shell's `Version` command could no longer identify
it. We now check the version string in the finished executable.

## The biggest surprise was in the Guide reader

On WarpOS, StormGCC 16.2 at `-O2` cut the five-round time from
99.266 seconds with StormGCC 2.95.2 at `-O1` to 90.784 seconds.
Adding LTO saved another 0.94 seconds and grew the file by 165 KiB.
We kept plain `-O2`.

We also tried larger read buffers. Going from 16 to 32 KiB saved
0.25% on 68k and 2.58% on PPC in the local load and layout tests.
We settled on 16 KiB per stream for 68k and 32 KiB for PPC.

The Guide reader used to ask the C library where it was in the file
over and over again. Since the reader already knew how many bytes it
had read, it could keep count and update the position after a seek.
On the PPC, five fresh node changes dropped from **3,724 ms to 512 ms**.
That one change made a bigger difference to browsing a Guide than
any compiler switch we tried.

## Further reading

The following links go online. The benchmark and raw data are
available separately from the browser.

- [A4000 results, method and downloadable report](https://github.com/leifo/alynx2/tree/bench-results/0.3/2027-01-01-a4000-060-ppc-pal)
- [68k profiling and memory measurements](https://github.com/leifo/alynx2/blob/aee98ef/ports/lynx-2.9.3/optimization.md)
- [Building the offline reader with SAS/C](https://github.com/leifo/alynx2/blob/aee98ef/ports/lynx-2.9.3/sasc/results.md)
