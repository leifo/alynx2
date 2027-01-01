# ALynx version history

## ALynx 2.0 RC1 for 68k (01.01.2027)

Changes since the 2.0 pre-release

- Lynx 2.9.3 replaces the earlier core. One integer build runs on
  68000 and later. HTTP uses bsdsocket.library on demand. HTTPS is
  available on 68020 and later with AmiSSL 6.2 and certificates.
- Read local Markdown, AmigaGuide, AutoDoc, HTML and text offline.
  Drop documents on the Workbench AppIcon. Optional xfdmaster.library
  unpacks supported local documents in memory.
- Use the keyboard and pointer independently. Preview links in the
  status bar, click form fields and choose ALynx, Dark ANSI or the
  Workbench palette. Save window positions and sizes in Settings.
- Add a bookmark with RAmiga+A and view the list with RAmiga+V.
  The supplied list contains Example Domain, DuckDuckGo Lite and a1k.org.
  The default homepage is `http://www.example.com/`.
- In Navigate, RAmiga+C copies the document address and RAmiga+L
  copies the selected link address. Clone Workbench Mode is now the
  third item under Display Settings.
- The 68k ZIP includes an AmigaGuide manual, a standalone HTML copy,
  a quick reference under Project > Help and offline sample files.

We also tested WarpOS (WarpUP) and SAS/C builds of ALynx, as well as
an experimental version of AmiSSL with PowerPC support. Choose
Project > Help > Compilers and benchmarks for the A4000 results.

## ALynx 2 with Lynx 2.9.3 (29.12.2026, experimental)

[Build a9ed323](https://github.com/leifo/alynx2/commit/a9ed323) connects
the upstream Lynx 2.9.3 core to the native Workbench Window, Own Screen
and Public Screen modes. All three ran under FS-UAE with AROS.
The [porting notes](https://github.com/leifo/alynx2/blob/alynx-unified/ports/lynx-2.9.3/portingnotes.md)
record the core changes, shared UI, tests and outstanding hardware checks.

## ALynx 2 development on the earlier core (December 2026)

The ALynx 2.0 pre-release was based on Lynx 2.4-FM. It incorporated the
HTML grammar, character tables and original user guide from Lynx 2.5
(released 02.05.1996). `Project > Help` opens the ALynx 2 quick guide,
which links to the Lynx 2.5 guide. The local start and help pages are
loaded from `PROGDIR:`.

Reload keeps the document position and selected link as far as the updated
page allows. `-book` opens the configured bookmark file at startup.
The earlier [2.5 integration notes](https://github.com/leifo/alynx2/blob/alynx-unified/version-leftout.md) refer to that core.

The Intuition display modes support scrollbars, clickable links, mouse
wheel scrolling and Amiga keypad navigation. Open File remembers its
drawer. Home uses the `HOMEPAGE:` setting in the active `lynx.cfg`.
ALynx displays local AmigaGuide files one node at a time with clickable
links. A separate Lynx 2.9.3
prototype was built for the Amiga Shell.

Lynx 2.5 import (`31762d9`) |
Lynx 2.9.3 prototype (`486541d`)

## ALynx 2.0 milestone (23.12.2026)

Native AmigaOS 3.0 build for 68020 and later, with `bsdsocket.library`
and HTTPS via AmiSSL. The milestone includes Workbench and public screen
windows, an own screen mode, configurable web search and native download
requesters. Historical tag `v2.0-milestone`.

## ALynx revival (21.12.2026) and v1.34 (22.12.2026)

On 21 December, Peter Marquardt's original sources were imported and
ALynx 1.33 was built with m68k-amigaos GCC and libnix. Native sockets
restored HTTP, and AmiSSL added HTTPS.

On 22 December, HTTPS form submission, Intuition menus and configurable
web search followed. The historical tag `v1.34` points to build `755c0cf`.

## ALynx 1.33 (03.02.1996)

Peter Marquardt's Amiga port, built with SAS/C. It was based on the
30.01.1996 snapshot of Lynx 2.4-FM.
Historical tag `original-sasc`.
