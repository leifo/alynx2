# ALynx 2

This branch also builds **Lynx 2.9.3 with the native ALynx Intuition UI**.
See the [2.9.3 build and test instructions](ports/lynx-2.9.3/README.md)
and [porting notes](ports/lynx-2.9.3/portingnotes.md).
The default Makefile and the description below refer to the earlier ALynx core.

ALynx 2 is a native text-mode web browser for AmigaOS 3.0 and later
on a 68020 or newer. It revives Peter Marquardt's ALynx 1.33 port of
Lynx 2.4-FM and incorporates the Lynx 2.5 HTML grammar and character
tables. It includes an Intuition interface, HTTP through
bsdsocket.library, HTTPS through AmiSSL, and a local AmigaGuide reader.

## Build and test

The [AmigaOS build workflow](https://github.com/leifo/alynx2/actions/workflows/amiga-build.yml)
builds and smoke-tests each push to `main`. Each successful run offers two
downloads under **Artifacts**. `ALynx-2-AmigaOS3-<commit>.zip` contains the
Amiga executable, runtime files and license notices.
`ALynx2-Source-<commit>.zip` contains the matching source.
GitHub keeps both archives for 30 days.

Build on Linux or WSL with the AmigaPorts m68k-amigaos GCC toolchain,
GNU make, Python 3 and the official AmiSSL SDK.

```sh
make -f Makefile.gcc AMISSL_SDK=/path/to/AmiSSL/Developer -j4
```

The executable is `build-gcc/ALynx`. On AmigaOS, put it next to
`lynx.cfg` and the help files from `src_alynx/distr/ALynx/`.
For network access, use a TCP/IP stack that provides bsdsocket.library
or the WinUAE socket emulation. HTTPS needs the separately installed
AmiSSL 6.2 runtime.

See [GCC-BUILD.md](GCC-BUILD.md) for toolchain details and [TEST-AMIGA.md](TEST-AMIGA.md)
for emulator and hardware checks. To run the offline checks, copy
`TestDisplay.html`, `example.html` and `test.html` beside the executable.
[version.md](version.md) records the port's history.

## Credits and licenses

Original Lynx by Lou Montulli, Michael Grobe, Charles Rezac and the Lynx
contributors. Original Amiga port by Peter Marquardt. Revived by
Leif Oppermann. See [LICENSES.md](LICENSES.md) and [COPYING](COPYING).
