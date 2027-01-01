---
project: "ALynx 2"
target: "AmigaOS 3.0+, m68k 68000+"
https_requires: "68020+, AmiSSL 6.2, bsdsocket.library V3+"
status: "experimental"
date: "2026-12-29"
branch: "lynx-2.9.3-intuition"
base_commit: "0f0acd822831d07e3163494e44bf157d11155795"
tested_commit: "a9ed323d0e80d9e5cbe02f2052133c0902404e8f"
upstream: "Lynx 2.9.3"
upstream_sha256: "174b7f2866a60f3247ba75f5c7dbb10b124aede4a1359312de15f3bfebd2050f"
model: "6.3 Astra Max"
toolchain: "m68k-amigaos-gcc 16.2, clib2"
network_at_tested_commit: "bsdsocket.library V3+ at startup, AmiSSL 6.2 for HTTPS"
network_after_appicon: "on demand for network lookups and connections"
local_packed_documents: "optional xfdmaster.library V39+"
elapsed_mm_ss: "45:50"
elapsed_seconds: 2750
timing_source: "user-reported elapsed time for this porting session"
build: "sh ports/lynx-2.9.3/build.sh"
smoke: "ports/lynx-2.9.3/smoke.py"
interactive_tests: "ports/lynx-2.9.3/START-HERE.txt"
tested_displays: ["window", "screen", "screen=AlynxTest"]
gui_environment: "FS-UAE, AROS ROM, 2 MiB Chip, 8 MiB Fast"
pending_targets: ["WinUAE with AmigaOS 3", "physical Amiga"]
---

# Porting Lynx 2.9.3 to the ALynx 2 Intuition interface

On 29 December 2026 the [first integrated build](https://github.com/leifo/alynx2/commit/a9ed323d0e80d9e5cbe02f2052133c0902404e8f)
ran in a Workbench window, on its own screen and on a named public screen.
**6.3 Astra Max took 45 minutes 50 seconds** for this jump, as timed by
Leif Oppermann. This measures the porting session through delivery of the
test ZIP. It excludes the earlier revival and Shell prototype. Measure
compilation separately when comparing toolchains.

## 68k release candidate (1 January 2027)

The metadata above describes the original porting session. For ALynx
2.0 RC1 use `alynx-unified` and `bash ports/lynx-2.9.3/release.sh 68k`.
The [build notes](README.md) document the integer target and TLS gate.

- The 68k build defines `ALYNX_68K_RELEASE` for the core, UI and version
  tag. Check the Amiga version, About, -version and HTTP agent together.
- [native_bookmarks.inc](native_bookmarks.inc) resolves HOME or PROGDIR:
  for both the menu and -book. The 68k ZIP includes an ordinary
  lynx_bookmarks.html. Unpack into a fresh drawer to protect existing lists.
  Search settings and startup must never populate the bookmark file.
- Edit [ALynx.guide](ALynx.guide) once. [guide_html.py](68k/guide_html.py)
  checks node references and builds the standalone edition. The 68k
  package adds [an introduction](68k/help.html) to the shared quick help.
  Leave the classic 1.33 manual and the upstream Lynx manual intact.

## Which code should I change?

The repository contains two build paths. For the integrated browser, start
with [build.sh](build.sh) and the [build and test instructions](README.md).
The script extracts a verified [upstream archive](https://invisible-island.net/archives/lynx/tarballs/lynx2.9.3.tar.bz2)
into a fresh `work.*/lynx2.9.3` tree. Edits there disappear on the next build.
See [68000 build measurements](optimization.md) for the compiler flags,
module selection and Amiga-specific LTO exceptions.
The experimental [SAS/C project](sasc/README.md) consumes that same prepared
tree. Test 11 produced a working 68000 offline viewer under WinUAE.
See the [SAS/C results](sasc/results.md) for size, rendering checks,
HTChunk timings and the remaining work on the network profile.
Keep changes in the following tracked files.

| Task | Edit here | Boundary to preserve |
| --- | --- | --- |
| Upgrade the core | [build.sh](build.sh), [amiga-clib2.patch](amiga-clib2.patch), [amiga-amissl.patch](amiga-amissl.patch), [intuition.patch](intuition.patch) | Apply the three patches in the listed order. Stage the shared readers before the Intuition patch. The ordinary [Makefile.gcc](../../Makefile.gcc) target still builds the earlier libnix browser. |
| Change menus, gadgets, screens, mouse or keyboard | [native_ui.c](../../src_curses/native_ui.c), [native_ui.h](../../src_curses/native_ui.h) | Both browsers share the UI. Keep Lynx-specific data behind the [adapter declarations](native_lynx.h) and guard differences with `ALYNX_293`. |
| Connect an action to the browser | [native_loop.inc](native_loop.inc), [intuition.patch](intuition.patch) | The patch includes the adapter inside upstream `LYMainLoop.c`. Lynx owns history, forms and the current document. Editing the old `src_alynx/src/LYMainLoop.c` affects only the earlier core. |
| Change startup, files or downloads | [native_io.c](native_io.c), [native_download.inc](native_download.inc), [lynx.cfg](lynx.cfg) | Keep AmigaDOS names at the user interface. Convert paths at the clib2 boundary. Keep explicit command-line destinations ahead of the homepage. |
| Change web search or TLS | [LYWebSearch.c](../../src_alynx/src/LYWebSearch.c), [amiga_tls.inc](amiga_tls.inc) | Search builds a URL and optional POST body. Upstream libwww handles HTTP. AmiSSL owns the TLS connection. |
| Change local document readers | [HTAmigaGuide.c](../../src_alynx/WWW/Library/lala/HTAmigaGuide.c), [HTAutoDoc.c](../../src_alynx/WWW/Library/lala/HTAutoDoc.c) | Edit the shared parser first. Check the adaptation hunks for `HTFile`, `HTInit` and `HTAnchor` when either reader changes. |

The adapter builds the shared Curses code with [native_compat.h](native_compat.h)
and exposes [a Curses header](include/curses.h) to Lynx. The upstream
configure step disables its own scrollbar and TLS detection. The script
then selects the native scrollbar and AmiSSL implementation. A configure
log alone cannot tell you whether the final binary supports HTTPS.

## From Peter's port to this build

[version.md](../../version.md) records the revival, the Shell prototype and
the original dates. Its early commit links refer to the private predecessor.
The [v2.0 pre-release](https://github.com/leifo/alynx2/releases/tag/v2.0)
and the integrated test build both use the product name **ALynx 2**.
Use `ALynx -version` for the upstream engine and About or `Docs/BUILD.txt` for
the revision.

| Stage | What changed for ALynx |
| --- | --- |
| 30 January / 3 February 1996 | Peter Marquardt built ALynx 1.33 with SAS/C from the 30 January Lynx 2.4-FM snapshot. |
| December 2026 revival | GCC with libnix, bsdsocket.library, AmiSSL including POST, then Intuition. [GCC-BUILD.md](../../GCC-BUILD.md) describes that toolchain and the ANSI console. |
| Selective 2.5 import | HTML grammar, character tables and guide, followed by reload position and `-book`. [version-leftout.md](../../version-leftout.md) describes gaps in that import only. |
| After v2.0 | [AutoDoc links](https://github.com/leifo/alynx2/commit/6d7d916), [Guide detection by content](https://github.com/leifo/alynx2/commit/3b2c328), [clipboard commands](https://github.com/leifo/alynx2/commit/440c86e) and the [iffparse.library fix](https://github.com/leifo/alynx2/commit/0f0acd8) formed the starting point. |
| 29 December 2026 | Reused the 2.9.3 Shell port and AmiSSL work. Built upstream Lynx and libwww against clib2, then connected the shared ALynx UI and readers. There were no separate ALynx ports of 2.6, 2.7 or 2.8 in this jump. |

### What changed upstream?

These are selected changes relevant to this port. The references are paths
inside the pinned source archive. They describe upstream development and
do not establish which features passed on AmigaOS.

| Release | Relevant changes | Upstream record |
| --- | --- | --- |
| 2.5 · 2 May 1996 | Client-side image maps, file and FTP charset mappings, fewer table warnings. The new build compiles the full map module. | `docs/CHANGES2.5` |
| 2.6 · 2 September 1996 | HTTP cache directives, POST resubmission decisions and charset handling in headers and HTML. | `docs/CHANGES2.6` |
| 2.7 · 15 February 1997 | Cookie parsing, quoting and HTTPS port handling. Site login still needs a separate test. | `docs/CHANGES2.7` |
| 2.8 · 10 March 1998 and later 2.8.x | Character translation, Unicode entities and, during 2.8.x, source caching and reparsing on resize. The Amiga display still uses Latin-1 cells. | `docs/CHANGES2.8`, `CHANGES`, `docs/README.chartrans` |
| 2.9.0 to 2.9.3 · 15 January 2024 to 26 May 2026 | Changes to stalled reads and key handling, then form submit overrides via `formaction`, search highlighting on wrapped lines and content encoding checks. | `CHANGES`, dated release entries |

## Interface and compatibility

Use the [ALynx quick guide](../../src_alynx/distr/ALynx/lynx_help/alynx_help.html)
for menus, shortcuts, keypad, display settings, title layout, bookmarks and
Guide navigation. The build points the quick guide’s user manual link at the bundled 2.9.3
manual. [TEST-AMIGA.md](../../TEST-AMIGA.md) covers earlier UI tests,
including scrolling, AutoDocs and clipboard. For this branch,
[START-HERE.txt](START-HERE.txt) takes precedence. In particular, Search
uses **RAmiga+S** and the seven buttons are Back, Next, Find, Reload, Home,
Go to URL and Search.

- **Screens.** RAmiga+1/2/3 changes the display within one session.
  A missing public screen can fall back to Workbench. Verify the actual
  screen name before recording a successful public-screen test.
- **Settings.** The active configuration contains `HOMEPAGE`, `STARTFILE`,
  `HELPFILE`, repeated `SEARCH` and `DOWNLOADDIR` entries. Display, search
  selection, drawer and warning preferences use shared `ENV:` / `ENVARC:`
  state. A separate drawer alone does not isolate saved preferences.
- **Local formats.** An extensionless Guide needs an initial `@database`
  directive and a valid entry node. AutoDocs use `TABLE OF CONTENTS` and
  same-document `SEE ALSO` targets. Keep ordinary text readable on a failed
  match. The [clipboard](../../src_curses/native_clipboard.c) uses unit 0
  and IFF FTXT/CHRS for mail addresses, link addresses and URL paste.

## Failures found during integration

| Symptom | Cause or observation | Fix and regression check |
| --- | --- | --- |
| A volume requester for `etc:` or a missing Unix helper | Cross-configuration picked up Linux paths and programs. | Strip host paths and use `PROGDIR:` for configuration and help and `T:` for temporary files. Test startup from a different drawer and a name containing spaces, `#` and `%`. |
| A transfer waits for a key | Shell readiness and Intuition event readiness are independent. | The native branch of `DontCheck()` in `LYUtils.c` skips the shell read. Test loading without input. Check cancellation separately on a stalled server. |
| AROS reports an Exec memory-list alert during HTTP | The same request succeeded under vamos. The underlying allocator failure remains unconfirmed. | Using clib2's slab allocator with `__slab_max_size = 4096` avoided the alert. Repeat a graphical POST and binary download on each target. |
| A click lands one row away | Lynx counts a logical title row even when Intuition draws the title in the border. | `native_row()` normalizes coordinates for both marking and hit testing. Check multi-line links after a resize. |
| Local HTML keeps its old width | The upstream reparse path excluded local HTML. Reparsing also loses edited form fields. | Cache HTML in memory, allow local reflow, skip reparse when fields have changed. A narrow window may clip an edited form. Check both cases. |
| TLS integration needs a native socket | clib2's file descriptor and the bsdsocket handle are distinct. | Check `FDF_IS_SOCKET` and pass `fd_Socket` to AmiSSL. Repeat trusted, untrusted, wrong-host and missing-library tests after any runtime change. |

## Evidence for a9ed323

The local build ran without GitHub Actions. The extracted ZIP executable
matched the one used in the graphical tests. These fingerprints identify
that delivery. Rebuilding with another date or revision changes the binary.

| Artifact | SHA-256 |
| --- | --- |
| `ALynx-2-Lynx-2.9.3-Intuition-WinUAE-a9ed323.zip` | `9724d7f16e119f728e974872f93c45fbda512b1dd58ad1e529fea85d1f565a2f` |
| `ALynx` | `ddd77b864e16d4a4656647ba5c9cb53d1c66d29de5352bdafbb9f187f110cef5` |

| Environment | Passed | How to repeat |
| --- | --- | --- |
| vamos, 68020, initial 4 KiB Shell stack | Version, paths, homepage precedence, UTF-8 input, hidden script, Guide node isolation and AutoDoc fragments. clib2 requests 128 KiB at startup. | [smoke.py](smoke.py) against the unpacked distribution |
| vamos, local server | HTTP/1.1 and HTTPS GET/POST, redirect, MIME charset, TLS rejection cases and missing AmiSSL error | Supply the AmiSSL 6.2 runtime with `--amissl-runtime` |
| FS-UAE, Workbench Window | Local HTML reflowed after shrinking the window. Clicking the first link opened the target. | `ALynx -term=window TestDisplay.html` |
| FS-UAE, Own Screen | Opened a Guide chapter and returned via the left edge. | `ALynx -term=screen TestGuide` |
| FS-UAE, named Public Screen | Typed `amiga` in the form on AlynxTest, switched to Own Screen and retained the text. | Open a public screen named AlynxTest first, then run `ALynx -term=screen=AlynxTest TestForm.html` |
| FS-UAE, local HTTP server | Search sent `q=amiga` via POST. The IFF link offered download and Save to RAM returned to the page. All four graphical runs exited with status 0. | Use a temporary search entry and a server returning a link to a binary IFF fixture. The graphical harness is external to this repository. |

### After AppIcon (b77e53f)

- [native_network.c](native_network.c) provides clib2's socket globals
  before libnet.a so the eager socket_init_exit.o is not linked. Keep the
  exit priority aligned with clib2. [network.patch](network.patch) guards
  lookup, connect, hostname and terminal polling. After a toolchain upgrade,
  check for unwanted socket constructors and rerun the offline tests.
- [native_xfd.c](native_xfd.c) owns library and buffer lifetimes.
  [xfd.patch](xfd.patch) adapts the staged Guide reader to memory or disk.
  [packed_document.inc](packed_document.inc) dispatches unpacked documents.
  See [README.md](README.md) for limits and the current build and tests.

### Next verification

1. Repeat [the interactive checks](START-HERE.txt) on WinUAE with AmigaOS 3
   and on hardware. Start offline with local files, then try online access.
   Record OS, CPU, RAM, screen mode, TCP/IP stack and build ID.
2. Check saved settings, clipboard, RTG display changes, long downloads,
   live searches and real sites. Treat the older test results as historical.
3. Before upgrading upstream again, review the [current exclusions](README.md#scope-of-this-test-build),
   refresh the three patches in build order and inspect rejected or
   offset hunks. Run the smoke suite with TLS and all three display checks
   against the extracted ZIP. Record the new commit and test environment
   separately from this baseline.

## 68000 baseline and optional HTTPS (30 December 2026)

- The 2.9.3 build passes the same CPU flags to every target object,
  configure and the final link. This selects the 68000 clib2 multilib.
  The historical Makefile.gcc target retains its own defaults.
- [native_network.c](native_network.c) checks Exec AttnFlags (AFF_68020).
  [cpu.patch](cpu.patch) guards the HTTP connection including redirects
  and CONNECT. [amiga_tls.inc](amiga_tls.inc) repeats the check before
  opening any AmiSSL library. No AmiSSL libraries or certificates are bundled.
- The configured homepage stays intact. On 68000/010 a secure homepage
  selects STARTFILE for startup and the Home button. On 68020+ only a
  failed implicit HTTPS start in interactive mode can trigger a local
  fallback. Explicit secure URLs must fail visibly when unavailable.
- Run [smoke.py](smoke.py) against the same executable on both CPUs.
  Include --amissl-runtime to check real TLS and --xfd-library for packed
  documents. For a graphical 68000 check use an up-to-date AROS ROM.
  The older bundled FS-UAE ROM hit an address error in ROM at 0xF9E5A9.
