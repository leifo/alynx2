# Lynx 2.9.3 with the ALynx 2 Intuition interface

This experimental build links the upstream 2.9.3 browser and libwww
to the existing native ALynx console and Intuition front end. Workbench
Window, Own Screen and named Public Screen share one browser session.
The classic ALynx build stays available through Makefile.gcc.

## Build locally

Use a Linux checkout, host GCC, make, sed, curl, patch, lha, tar with bzip2,
sha256sum, Python 3 and zip. Put the Amiga GCC 16.2 cross compiler with
clib2 on PATH. Set AMISSL_SDK to the absolute path of the AmiSSL 6.2
Developer directory. The toolchain setup in GCC-BUILD.md also applies.

```sh
export AMISSL_SDK=/path/to/AmiSSL/Developer
JOBS=8 sh ports/lynx-2.9.3/build.sh
```

The script verifies the [upstream tarball](https://invisible-island.net/archives/lynx/tarballs/lynx2.9.3.tar.bz2)
and [XFD developer archive](https://aminet.net/util/pack/xfdmaster_dev.lha)
against pinned SHA-256 values. Only the XFD C headers are extracted.
For an offline build, put both archives in
`build-gcc/lynx293/downloads/` first. The script prints the final package
directory and ZIP path. It creates a fresh work directory for each build.
The optional first argument replaces the default output directory.

## Integration

- The build stages the upstream sources, AmigaGuide and AutoDoc readers.
  It applies the clib2, AmiSSL, Intuition, network and XFD patches in order.
  The legacy browser sources remain separate.
- The display adapter handles GadTools events, ASL file and screen mode
  requesters, clipboard, scrollers, edge navigation and the title bar.
  Lynx retains the history, link data, forms and document parsing.
- Internal paths use the clib2 volume mapping. AmigaDOS command-line names
  and requester results are resolved before conversion into file URLs.
  The distributed configuration and help are relative to PROGDIR:.
- HTTP/1.1 uses bsdsocket.library. The AmiSSL adapter uses the native
  socket descriptor, verifies the certificate and checks the requested
  host. HTTPS fails closed when AmiSSL is absent or verification fails.
- Source caching in memory enables window reflow without another request
  for cached HTML, including local HTML. Documents with unsent form edits
  can temporarily clip after a resize to preserve values.

## Reading files offline

Supply a local file on the command line or configure a local homepage
such as `HOMEPAGE:file://localhost/PROGDIR/TestDisplay.html`. With no
argument the supplied configuration requests DuckDuckGo Lite, an online page.
Local documents, Help and links to other local files need no TCP/IP stack.
The first network lookup or connection opens bsdsocket.library V3+.
If unavailable, ALynx reports the error and retries on the next request.
After a successful open the library stays open until shutdown.

Install xfdmaster.library V39+ in LIBS: for optional on-demand unpacking
of trusted local documents. No XFD runtime is distributed. Without it
ALynx uses the regular file reader. With it, Shell, Open File and AppIcon
use the same reader for PowerPacker and other supported data formats.

- One packing layer, regular files up to 1 MiB, known unpacked length up
  to 2 MiB. Larger source files bypass XFD. Leave extra RAM for rendering.
- Only data packers are eligible. ALynx refuses recognized executables,
  password-protected data and unpacked content containing a NUL byte.
  Installed XFD modules run native code. Use files and modules you trust.
- Text, AutoDoc, HTML and AmigaGuide are read in memory. The original URL
  remains the base for links. One packed Guide may stay in memory while
  following node links. No unpacked copy is written beside the source.
- No XFD processing of HTTP responses or downloads. Archive browsing
  (XAD) is deferred.

## Testing

Read START-HERE.txt for the three display modes and local fixtures.
For automated checks install amitools with its 68k emulator, and OpenSSL
for the optional TLS checks. Use the extracted OS3 runtime directory for
TLS, with its Libs and Certs subdirectories. The server is loopback-only.

```sh
python3 ports/lynx-2.9.3/smoke.py /path/to/unpacked/distro \
  --amissl-runtime /path/to/AmiSSL \
  --xfd-library /path/to/xfdmaster.library
```

Both runtime options are optional. Local tests disable bsdsocket.library
and check the library manager log for open attempts. With XFD installed
the suite generates PP20 fixtures and verifies that inputs stay intact.

The checks cover the actual 68k executable, version, 4 KiB initial shell
stack, HTML and UTF-8 input, DOS paths, homepage, Guide nodes, AutoDoc
links, HTTP redirects, GET and POST. TLS checks include a missing runtime,
untrusted certificate, mismatched host and successful verified requests.

## Scope of this test build

- Target AmigaOS 3.0+ on a 68020 or newer. Use Fast RAM.
- The display uses the Amiga Latin-1 character set. Expect substitutions
  for unsupported Unicode characters. This build has no JavaScript engine.
- External Unix decompressors and mail programs are not required.
  The build omits external content decompressors, IPv6, news, directory
  editing and session files. A mail link opens the ALynx address requester.
- The GUI and loopback tests are distinct from testing on a physical
  Amiga or WinUAE with a particular graphics card, system font and stack.

The source of the Amiga integration is in
[leifo/alynx2](https://github.com/leifo/alynx2/tree/lynx-2.9.3-xfd-offline).
The ZIP contains BUILD.txt with the tested revision. Licensing information
for the imported core is in the upstream COPYING and COPYHEADER files
(packaged as Lynx-COPYING and Lynx-COPYHEADER), alongside the ALynx notices.
