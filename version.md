# ALynx version history

## ALynx 2 with Lynx 2.9.3 (29.12.2026, experimental)

[Build a9ed323](https://github.com/leifo/alynx2/commit/a9ed323) connects
the upstream Lynx 2.9.3 core to the native Workbench Window, Own Screen
and Public Screen modes. All three ran under FS-UAE with AROS.
The [porting notes](https://github.com/leifo/alynx2/blob/lynx-2.9.3-intuition/ports/lynx-2.9.3/portingnotes.md)
record the core changes, shared UI, tests and outstanding hardware checks.

## ALynx 2 development on the earlier core (December 2026)

The original ALynx 2.0 release is based on Lynx 2.4-FM. It incorporates the
HTML grammar, character tables and original user guide from Lynx 2.5
(released 02.05.1996). `Project > Help` opens the ALynx 2 quick guide,
which links to the Lynx 2.5 guide. The local start and help pages are
loaded from `PROGDIR:`.

Reload keeps the document position and selected link as far as the updated
page allows. `-book` opens the configured bookmark file at startup.
[Lynx 2.5 changes still pending](version-leftout.md)

The Intuition display modes support scrollbars, clickable links, mouse
wheel scrolling and Amiga keypad navigation. Open File remembers its
drawer. Home uses the `HOMEPAGE:` setting in the active `lynx.cfg`.
ALynx displays local AmigaGuide files one node at a time with clickable
links. A separate Lynx 2.9.3
prototype was built for the Amiga Shell.

[Lynx 2.5 import](https://github.com/leifo/alynx/commit/31762d9) |
[Lynx 2.9.3 prototype](https://github.com/leifo/alynx/commit/486541d)

## ALynx 2.0 milestone (23.12.2026)

Native AmigaOS 3.0 build for 68020 and later, with `bsdsocket.library`
and HTTPS via AmiSSL. The milestone includes Workbench and public screen
windows, an own screen mode, configurable web search and native download
requesters. [Tag v2.0-milestone](https://github.com/leifo/alynx/tree/v2.0-milestone)

## ALynx revival and v1.34 (December 2026)

The SAS/C code was brought up on m68k-amigaos GCC with libnix. Native
sockets and AmiSSL restored HTTP and added HTTPS, including form POST.
Intuition menus and configurable web search followed.
[Tag v1.34](https://github.com/leifo/alynx/tree/v1.34)

## ALynx 1.33 (03.02.1996)

Peter Marquardt's Amiga port, built with SAS/C. It was based on the
30.01.1996 snapshot of Lynx 2.4-FM.
[Tag original-sasc](https://github.com/leifo/alynx/tree/original-sasc)
