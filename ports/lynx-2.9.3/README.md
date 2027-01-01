# Lynx 2.9.3 with the ALynx 2 Intuition interface

The 68k release candidate **ALynx 2.1 RC1** links the upstream 2.9.3 browser and libwww
to the existing native ALynx console and Intuition front end. Workbench
Window, Own Screen and named Public Screen share one browser session.
The classic ALynx build stays available through Makefile.gcc.

Run `ALynx ALynx.guide` for the offline user manual or open
`ALynx-Guide.html` in a desktop browser. Both editions come from
one AmigaGuide source. Project > Help opens the quick reference.
`START-HERE.txt` contains installation notes and hardware checks.

## Markdown

Open `TestMarkdown.md` in the distribution with
`ALynx -term=screen TestMarkdown.md`. Follow a heading in Contents,
try the local links and use Back. Switch to a Workbench window and
resize it. The original source is cached for reflow. Use `-source` to
read the original bytes.

- Recognises `.md`, `.markdown`, `text/markdown` and `text/x-markdown`.
  Plain text responses also use the URL suffix. Ordinary .txt stays plain.
- [MD4C 0.6.0](https://github.com/mity/md4c/tree/v0.6.0) renders CommonMark
  with simple tables and URL autolinks. Raw HTML is shown literally.
  Lynx handles layout, search, history and relative URLs. The first
  heading supplies the title. Contents lists up to 128 headings with
  simple ASCII fragment IDs. IDs may differ from GitHub for punctuation
  or non-ASCII text.
- Intuition uses bold and italic text. See Colour schemes below.
- Leave Fast RAM for parsing and the source cache. Beyond 512 KiB of
  Markdown or 2 MiB of generated HTML the reader falls back to plain text.
  These limits apply to conversion buffers, not total browser memory.

## AmigaGuide and links

Back follows normal browser history across Guide boundaries. From an
entry node you can return to the page that opened the guide. ALynx
checks the file during the node scan. Valid UTF-8 is recognised and
classic guides use Latin-1. The setting for web pages is unaffected.

Intuition links are underlined in the link colour without synthetic
bold. Bold and italic runs use a small reusable bitmap to keep soft
font overhang inside the text cells. If allocation fails, the text
remains readable in the regular font.

In all three Intuition modes, pointing at a link highlights it and
previews its destination in the status bar. Enter follows the keyboard
selection, even when the pointer is over a different link. Click to
follow the link under the pointer. Move off it before releasing to
cancel. The keyboard highlight takes precedence when both coincide.
Moving away restores the previous status. Prompts and text entry
take priority over previews.

## Bookmarks

Run `ALynx -book` for an offline start. The 68k distribution supplies
`DefaultBookmarks.html` separately. On first use of the standard list,
ALynx copies it to a writable bookmark drawer if the file is absent.
The initial entries are DuckDuckGo Lite, amigascne.org, German Wikipedia,
Aminet, the Amiga Hardware Database and a1k.org. Search uses the query
templates in lynx.cfg independently of these ordinary HTML links.

To add selected defaults to an existing list, open DefaultBookmarks.html,
select a link, press RAmiga+A and choose L. To update a portable installation,
copy your previous list into the new drawer before first launch.

In Intuition, **Bookmarks > Add Bookmark...** (RAmiga+A) invokes Lynx's
usual `a` command. When prompted, choose D for the document or L for
the selected link, then confirm the title. **View Bookmarks** (RAmiga+V
or plain `v`) opens the full list. Select a link there and press `r` to
remove it. Both ALynx and ALynxPPC can save and remove bookmarks. The offline
SAS/C viewer remains read-only.

The menu shows the first entries of the active Lynx HTML bookmark file
in file order, up to the space available on the screen. Only the labels
are shortened. Additions and deletions refresh the menu. Use View
Bookmarks to refresh it after editing the file externally.

With HOME unset or empty, both browsers use **PROGDIR:lynx_bookmarks.html**
beside the executable. A configured HOME takes precedence. For one shared
list, put both executables in the same drawer or set HOME to the same
writable drawer. Save Settings does not affect bookmarks. If you have an
older file in T:, copy it to the new location before rebooting. Check for
an existing list there first. ALynx never migrates or merges lists on startup.

## Window position and size

Move and resize the window, then choose **Settings > Save Settings**.
ALynx keeps one layout for Workbench and one shared by named public
screens. It saves the outer rectangle in pixels in `ALynxWindow` or
`ALynxPublicWindow` in ENV: and ENVARC:. Saving on Own Screen leaves
both layouts alone.

**Settings > Display Settings > Reset Window** immediately restores
the standard window at the left edge below the screen bar, up to
680 by 280 pixels. Save Settings again to make the reset permanent.
When a saved window no longer fits, ALynx tries the standard size,
then the largest usable window below the screen bar. Starting on a
smaller screen does not overwrite your saved layout.

## Input and prompts

Shift + Up/Down pages through the document. Shift + Left/Right still
cycles public screens outside text entry. Click anywhere across a text
field to focus it, including the empty part. Passwords remain masked.

Questions that need a keypress, such as a cookie decision, use a contrasting
status bar. **Settings > Other Settings > Beep on Prompt** also requests
the system alert once per question. Its sound or flash depends on system
preferences. Use Save Settings to persist the switch (ALynxBeepOnPrompt).

The default HTTP User-Agent is `ALynx/2.1 (AmigaOS 3; m68k) Lynx/2.9.3`.
Use `-useragent` to override it.

## Colour schemes

Open **Settings > Colour Scheme**. A checkmark shows the active palette.
Selecting another scheme repaints the current page immediately.
Use **Settings > Save Settings** to remember it across launches
(`ENV:ALynxColourScheme` and `ENVARC:ALynxColourScheme`).

- **Use WB Palette** uses the host screen's pens. On Own Screen it samples
  the Workbench colours when opened or selected. Reselect it after
  changing Workbench preferences.
- **Dark ANSI** keeps the black background, white text and cyan links
  of NComm ANSI. On an eight-colour Own Screen it uses amber for the
  selection, teal for headings and Find matches, slate for code and
  dark brown for quotations. ASL drawers use teal or steel blue on black.
  A saved NComm ANSI preference selects Dark ANSI and is updated on save.
- **ALynx** is the default. It combines the grey background and soft
  highlights of [MagicWB 2.1p](https://aminet.net/package/util/wb/MagicWB21p)
  with dark red headings. The eight-colour Own Screen uses blue links,
  white text on blue for the selection, salmon for Find matches, light
  grey for code and beige for quotations. Code text stays black.
  A saved MagicWB preference selects ALynx and is stored as ALynx on save.

Only Own Screen loads a palette. Workbench windows and other public
screens use existing pens with contrast checks. The exact colours depend
on the host palette and hardware. Low-depth screens keep usable text
when no suitable accent is available. ANSI and dump output are unchanged.

## Build locally

Use a Linux checkout, host GCC, make, sed, curl, patch, lha, tar with bzip2,
sha256sum, Python 3 and zip. Put the Amiga GCC 16.2 cross compiler with
clib2 on PATH. Set AMISSL_SDK to the absolute path of the AmiSSL 6.2
Developer directory. The toolchain setup in GCC-BUILD.md also applies.

```sh
export AMISSL_SDK=/path/to/AmiSSL/Developer
JOBS=8 sh ports/lynx-2.9.3/build.sh
```

The script verifies the [upstream tarball](https://invisible-island.net/archives/lynx/tarballs/lynx2.9.3.tar.bz2),
the [XFD developer archive](https://aminet.net/util/pack/xfdmaster_dev.lha)
and [MD4C](https://codeload.github.com/mity/md4c/tar.gz/refs/tags/v0.6.0)
against pinned SHA-256 values. Only the XFD C headers are extracted.
For an offline build, put all three archives (MD4C as `v0.6.0`) in
`build-gcc/lynx293/downloads/` first. The script prints the final package
directory and ZIP path. It creates a fresh work directory for each build.
The optional first argument replaces the default output directory.

## Reader and arithmetic profiles

Use `bash ports/lynx-2.9.3/release.sh ALynx` for the standard browser.
The profile selects m68k-amigaos-gcc 16.2.1b with clib2, `-m68000`,
`-msoft-float` and INT1. The core uses `-Os` and selective LTO. HTML,
GridText, UCAux, SGML and HTChunk use `-O2` without LTO. The native UI,
version tag and network exit hook stay outside LTO too. See BUILD.txt in
the package and [optimization.md](optimization.md).

For [WarpOS](warpos/README.md) choose `ALynxPPC`. The default `all`
builds both browsers and generates the [SAS/C project](sasc/README.md)
in separate subdirectories of `build-gcc/release/`. Use `68k`, `ppc` or
`sasc` for one target.
The optional second argument selects a different output root. Set
`DOWNLOADS` to an absolute directory to share the verified archives.
With `all`, the PPC and SAS/C stages reuse the 68k downloads automatically.

The release script overrides benchmark environment variables. Use the
[Bench 0.3 instructions](bench03/README.md#rebuilding-from-the-repository-root)
for the 68020, 68060, floating-point, native SAS/C and alternate PPC
measurements. The low-level build scripts remain available for staging.

Sequential local documents use a 16 KiB stdio buffer in clib2. WarpOS uses
32 KiB. Both ports request the buffer before the first probe and let libc
manage its lifetime. Parser and network blocks remain 4 KiB. AmigaGuide
counts successful byte reads locally and resets its position only after
a successful seek. The lookahead for classic CR line endings is covered
by file and memory tests.

The 68k patch represents MIME quality and conversion time in millionths
and configuration delays in milliseconds. Non-representable fractions are
truncated toward zero. It uses wide intermediates for transfer rates and
progress. None of the three integer executables imports the three IEEE math libraries.
The external AmiSSL 6.2 OS3 runtime still opens IEEE libraries for HTTPS.
Keep the system libraries installed. WarpOS keeps its own arithmetic.

Bench 0.2 RunAll on one A4000/060 measured 5.18% more time per round
for INT1 with 68000 code and 0.69% less with 68060 code. These results
apply to the benchmark binaries. The main benefits of the integer profile
are smaller executables and fewer startup dependencies. The selectable
float profile makes the performance tradeoff easy to recheck.

## Integration

- The build stages the upstream sources, AmigaGuide and AutoDoc readers.
  It applies the clib2, AmiSSL, Intuition, network, XFD, Guide charset,
  Markdown, CPU, usability and local-reader patches, then the optional integer patch.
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
argument the supplied configuration requests DuckDuckGo Lite on 68020+.
On a 68000 or 68010, startup and Home use STARTFILE whenever the configured
homepage uses HTTPS. Local and HTTP homepages work on every CPU. On 68020+
the interactive browser can fall back to a local STARTFILE if its implicit
HTTPS homepage fails. Explicit HTTPS requests never fall back to HTTP.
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
- Text, AutoDoc, HTML, Markdown and AmigaGuide are read in memory. The original URL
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

The default binary runs in 68000 and 68020 modes. The tuned 68060 binary runs
in vamos 68040 mode. Tests cover version, a 4 KiB initial shell
stack, HTML and UTF-8 input, DOS paths, homepage, Guide nodes, AutoDoc
links, local and HTTP Markdown, HTTP redirects, GET and POST. TLS checks include a missing runtime,
untrusted certificate, mismatched host and successful verified requests.
With an integer binary, the local and HTTP tests disable all three IEEE
libraries. The optional TLS test runs with AmiSSL's normal dependencies.
The suite checks actual 16 KiB DOS reads, CR-only Guide node selection,
decimal delays, fractional suffix weights and the HTTP Accept header.

## Scope of the 68k release candidate

- Target AmigaOS 3.0+ on a 68000 or newer. Use Fast RAM. HTTPS needs a 68020+ and AmiSSL 6.2.
- The display uses the Amiga Latin-1 character set. Expect substitutions
  for unsupported Unicode characters. This build has no JavaScript engine.
- External Unix decompressors and mail programs are not required.
  The build omits external content decompressors, IPv6, news, directory
  editing and session files. A mail link opens the ALynx address requester.
- The GUI and loopback tests are distinct from testing on a physical
  Amiga or WinUAE with a particular graphics card, system font and stack.

The source of the Amiga integration is in
[leifo/alynx2](https://github.com/leifo/alynx2/tree/alynx-unified).
The ZIP contains BUILD.txt with the tested revision. Licensing information
for the imported core is in the upstream COPYING and COPYHEADER files
(packaged as Lynx-COPYING and Lynx-COPYHEADER), alongside the ALynx notices.

MD4C is statically linked under the MIT license. The distribution includes
its copyright and license in MD4C-LICENSE.txt.
