# Lynx 2.5 changes left out of ALynx 2

This list records upstream changes for later review. The native ALynx 2
build uses Peter Marquardt's Lynx 2.4-FM base and selectively incorporates
features from the Lynx 2.5 release of 02.05.1996.

| Area | Still outside the import |
|---|---|
| HTML rendering | Client-side image maps (`MAP`, `AREA` and `USEMAP`) rendered as navigable link lists, including maps in a separate document. The imported DTD recognizes the tags and attributes. The map renderer and `LYMap.c` are pending. Lynx 2.5's additional renderer handling for `OBJECT` and `BODYTEXT` is also pending. |
| Character conversion | Japanese EUC-JP and Shift-JIS translation and its command-line and options settings. Additional HTTP MIME charset handling and suffix-to-charset mappings for local files and FTP. ALynx has its own UTF-8 handling. |
| Navigation and configuration | The `-realm` start-scope filter, startup `-reload` and the separate no-cache link command, `-nofrom` and `-noreferer`, `MINIMAL_COMMENTS`, and `SAVE_SPACE` for suggested print and download paths. ALynx has its own `DOWNLOADDIR` settings and native download requester. |
| Older protocols | The Lynx 2.5 fixes for NNTP and news listings, `mailto:` URLs, and the changes to the Finger and CSO/PH gateways. |
| Other platforms | Unix and VMS build changes and the S-Lang terminal backend. ALynx has native AmigaOS GCC, Intuition and ANSI support. |
| Upstream fixes | Remaining changes to form submission, response handling including `Content-Encoding`, rendering, and memory management. Review individual patches against ALynx's own HTTP/1.1 and HTTPS-POST code before carrying them over. |

HTML grammar, character tables, the bundled user guide, reload position
and startup with `-book` are recorded in [version.md](version.md).
The full upstream change list is the `CHANGES` file in the
[Lynx 2.5 release archive](https://ftp.funet.fi/index/vms/networking/lynx/lynx2-5/).
