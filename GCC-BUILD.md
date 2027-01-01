# ALynx 2.0 classic GCC build

For the 2.1 release candidate use the [Lynx 2.9.3 build](ports/lynx-2.9.3/README.md)
and run `bash ports/lynx-2.9.3/release.sh 68k`. The steps below describe
the original 2.0 browser.

## Toolchain and build

The native m68k build has been tested with the AmigaPorts m68k-amigaos GCC
16.2-rc28 toolchain (GCC reports 16.2.1b), Linux x86_64, GNU make, Python 3 and
the bundled NDK/libnix. Use Linux or WSL on a case-sensitive filesystem with
symlink support. See [toolchain releases](https://github.com/AmigaPorts/m68k-amigaos-gcc).

Put the toolchain's bin directory on PATH, then run:

    make -f Makefile.gcc clean
    make -f Makefile.gcc AMISSL_SDK=/path/to/AmiSSL/Developer -j4

The result is `build-gcc/ALynx`, an Amiga Hunk executable for AmigaOS 3.0
and a 68020 or newer. The build recompiles the WWW, Curses and helper
libraries from source and links with libnix. Networking uses the native
bsdsocket.library interface. The bundled `alyadd.tgz` contains the original
helper sources used by `gcc/prepare.py`.

This source snapshot is based on the private ALynx repository at
`06c443f02e0792178dc88c5242c9a8a43eb1bfe3`. It includes the GCC build inputs
and runtime assets. The original source archive, historical binaries and
repository history are preserved separately. See [LICENSES.md](LICENSES.md).

## AmiSSL HTTPS

Download the official AmiSSL 6.2 SDK and AmigaOS 3 runtime from
https://github.com/jens-maus/amissl/releases/tag/6.2 .
Extract the SDK, and point AMISSL_SDK at its Developer directory.
The SDK provides the headers and m68k library vectors; the matching runtime
must be installed on the target using the AmiSSL installer. AmiSSL is loaded
only when HTTPS is requested. Neither its runtime nor SDK is bundled here.

HTTPS supports direct HTTP/1.1 GET, HEAD and URL-encoded form POST over
TLS 1.2 or newer. Certificate chains and DNS names/IP SANs are verified before
HTTP is sent; DNS names use SNI. A 303 after POST follows with a GET.
HTTPS proxies, gateways, authentication retries, HTTP/2, POST resubmission
on 307/308 and redirects down to HTTP are unsupported. Default verification
uses AmiSSL's installed trust store. Set the Amiga clock correctly.
For a private local test only, ALYNX_CA_FILE can specify a trusted PEM
CA file instead of the default roots; leave it unset for public websites.

## Startup stack

libnix allocates a separate stack before main() if the caller's existing stack
is smaller than 256 KiB. It restores the original stack on exit. A larger
caller stack is left intact. The browser also verifies the active task's stack
bounds at the beginning of main() and returns 20 if they are insufficient or
invalid. If allocation fails, libnix reports the failure and aborts startup.
No manual Stack command is required. The size is a conservative test value,
not a measured worst-case stack requirement.

To check startup under WinUAE, deliberately set a small shell stack, then run:

    Stack 4096
    ALynx -cfg=lynx.cfg -version
    Stack
    Execute TestHTTP

    Execute TestHTTPS

The shell should still report its original 4096-byte stack afterwards.
The automated smoke tests launch with a 4 KiB caller stack (and separately
check startup with a large 512 KiB caller stack). Physical hardware testing
of automatic stack allocation remains pending.

## Verification

    python3 gcc/smoke.py --vamos /path/to/vamos

Requires amitools with its emulator support. Verified version and local HTML
dump, including heading, text and link. Native HTTP loopback tests verify
the actual 127.0.0.1 address, hostname lookup, the Host header (including
an explicit port) for direct HTTP/1.0 virtual hosting, request bytes, response HTML,
a refused connection, and local HTML / graceful HTTP failure without a
socket library. The earlier libnix select/timer issue is bypassed.
Content-Type tests cover bare text/html, charset parameters with and without
spaces, mixed case, quoted parameters, legacy charsets and text/plain.
Media-type selection now ignores parameters: HTML with charset=utf-8 is
rendered as HTML, and text/plain remains literal text. This does not add
UTF-8 decoding or Unicode display; non-ASCII characters may render incorrectly.

    python3 gcc/smoke_https.py --vamos /path/to/vamos --amissl-runtime /path/to/AmiSSL

The HTTPS smoke test needs Python 3, host openssl (to generate temporary test
certificates), and extracted official OS3 runtime. It runs the actual 68020
AmiSSL runtime in vamos, using a local TLS server. Verified TLS 1.3, DNS/SNI
and IP SAN, complete HTML body, and rejection of an untrusted CA and a wrong
certificate identity before any HTTP request. No verification bypass.
Public HTTPS was attempted in vamos, but external DNS resolution failed.
A later WinUAE test succeeded (see below). Physical Amiga hardware remains
untested. vamos also reports library expunge/orphan-memory warnings on exit;
native shutdown and resource handling warrant real hardware tests.
The vamos build does not implement every native call (notably IoctlSocket,
SocketBaseTagList and gethostname); nonblocking network behavior, FTP/news,
native custom-screen display and physical hardware remain unverified.
Roadshow is the preferred real hardware test stack. For WinUAE, enable its
bsdsocket.library emulation rather than running a separate TCP/IP stack.

## Native Intuition display

Use `-term=screen` for the own-screen display and `-term=window` for the
resizable Workbench window. Intuition menus and GadTools buttons provide
the Project, Navigate and Settings actions. Settings can switch the display,
select an own-screen mode through ASL, and save the startup display in the
Amiga environment. An explicit `-term` overrides the saved display. When
selecting a mode from a public-screen window, it applies the next time Own
Screen opens. The legacy quoted `"-term=screen PUBLICNAME"` and
`"-term=screen HEXMODEID"` startup forms remain accepted.

The display can be changed without leaving the current document. Window
resize and screen switches reflow cached HTML and plain text using the same
source buffer as ANSI Ctrl+W. The native grid follows the window rather than
the ANSI `COLS` and `LINES` overrides. Use [TEST-AMIGA.md](TEST-AMIGA.md) for
the native test sequence and [TestDisplay.html](TestDisplay.html) offline.

## Interactive ANSI console

The original interactive-start crash in the GCC build was reproduced in vamos
even with a local HTML file. The cause was mismatched calling conventions:
newwin() and subwin() declared CreatWindow() locally without its __regargs
attribute. They now use the single shared declaration in acurses.h.

    python3 gcc/smoke_interactive.py --vamos /path/to/vamos

This pseudo-terminal test starts from a 4 KiB caller stack and verifies local
HTML and loopback HTTP rendering, Enter/link navigation, cursor-left/back,
and Q/Y/clean exit through the actual ANSI Curses implementation.

    python3 gcc/smoke_interactive.py --vamos /path/to/vamos --amissl-runtime /path/to/AmiSSL

The optional HTTPS test repeats the same interactive navigation using the
actual AmiSSL OS3 runtime and temporary locally trusted certificates. It
keeps certificate validation enabled and uses a local TLS server.
The interactive tests also submit a URL-encoded form over HTTP and HTTPS.
The server checks the form field, Content-Type and Content-Length framing,
and the HTTPS test covers both a direct result and a 303 redirect to a GET.

For a native test, use an AmigaShell window and explicitly select the ANSI
console. At startup ALynx measures the character grid of its output console
through the CON:/RAW: handler. Valid `COLS` and `LINES` overrides take precedence
independently. The older `columns` alias is also accepted when `COLS` is absent
or invalid. Without either console size information or an override, ALynx
uses 80 columns and 24 lines. Enlarge the window and restart ALynx if the
console is too small. Resize the window before launching ALynx to test the
probe, and clear old overrides such as `Set COLS 78` for this test.

    ALynx -cfg=lynx.cfg -term=ansi http://httpforever.com/
    ALynx -cfg=lynx.cfg -term=ansi https://example.com/

While browsing in ANSI mode, resize the AmigaShell window and press
**Ctrl+W** to refit the current page. ALynx queries the console again.
`COLS` and `LINES` still override their own dimensions independently, and
a handler that cannot report a dimension keeps the current value for it.
Ctrl+L redraws the display at its current size.

A width change renders buffered HTML and plain text again from memory.
It makes no network request and does not resubmit a form. Edited form
values are preserved. ALynx retains up to 128 KiB of input per cached
page. If the source is unavailable, Ctrl+W can still adjust the height
and reports that the page width was held.

Use Enter to follow a link, left arrow to go back, and Q then Y to exit.
Interactive browsing and arrow-key navigation were confirmed in WinUAE on
the pre-POST milestone (897442e). The HTTPS POST build still needs a WinUAE
test, and the graphics/custom-screen mode remains unverified.

To test a live form with the AmiSSL runtime installed:

    ALynx -cfg=lynx.cfg -term=ansi https://lite.duckduckgo.com/lite/

Enter a query, select Search and submit. The automated test uses a local
server so it can also verify the request bytes.
Local file links without an explicit Amiga volume/directory can resolve
incorrectly; the automated file test uses absolute file URLs. This is
separate from the Curses fix.

## WinUAE and real hardware tests

### Confirmed milestones: 2026-12-22

Leif Oppermann confirmed that the native gcc-bsdsocket Host-header fix
retrieved and rendered http://ada.untergrund.net/ under WinUAE using
bsdsocket.library emulation. The gcc-amissl build then successfully
retrieved https://example.com/ with -dump -nolist under WinUAE, yielding
the complete HTML source. That confirms the public HTTPS response path
with AmiSSL; the exact negotiated TLS version and certificate chain were
not logged in that user test. The raw HTML was reproduced in vamos with
Content-Type: text/html; charset=utf-8 and corrected by the MIME fix.
The subsequent MIME fix was confirmed under WinUAE: https://example.com/
returned formatted text rather than raw HTML. All user tests used WinUAE,
not physical Amiga hardware; Roadshow on physical hardware is unverified.

### Reproduce

Copy ALynx, the original lynx.cfg and test.html from the test ZIP to a
directory, set the current directory to it, and from AmigaShell run:

    ALynx -cfg=lynx.cfg -version
    ALynx -cfg=lynx.cfg -dump -nolist file://localhost/PROGDIR:test.html

If PROGDIR: is not resolved, use the actual Amiga volume/path in that URL,
e.g. file://localhost/Work:ALynx/test.html. Then try ALynx on the same local
file without -dump, and if it works, test plain HTTP against a trusted server
on the local LAN using its IP address. Start the native TCP/IP stack first.
With the matching AmiSSL runtime installed and a working network, try:

    ALynx -cfg=lynx.cfg -dump -nolist https://example.com/

This is an experimental browser: legacy HTML and HTTP parsing are not audited.
Do not use this build for confidential browsing.

### AmigaShell test scripts

The test package includes the scripts from `gcc/amiga-tests/`.
Copy the scripts beside the ALynx executable and lynx.cfg, change to that
directory, and run in AmigaShell:

    Execute TestHTTP
    Execute TestHTTPS

TestHTTP appends a formatted HTTP dump to `httpforever-sslbranch-mimefix.out`.
TestHTTPS appends a formatted HTTPS dump to `example.com-sslbranch-mimefix.out`
(requires the separately installed AmiSSL 6.2 runtime).
The scripts append (do not overwrite); delete or rename old output files
before a fresh test if you need a single run per file.
