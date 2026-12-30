#ifndef ALYNX_NATIVE_ROLES_H
#define ALYNX_NATIVE_ROLES_H

/* In Intuition mode only, the three ANSI colour bits are available for
 * document roles. Leave both 0 and the reset colour (7) as normal text. */
enum NativeRole {
    DOC_NORMAL, DOC_HEADING, DOC_CODE, DOC_PRE, DOC_EM, DOC_QUOTE, DOC_STRONG
};
struct DocumentPens {
    unsigned short heading, code, emphasis, inline_bg, pre_bg, quote_bg;
    unsigned short hover_fg, hover_bg;
    unsigned short info_fg, info_bg;
    unsigned short match_fg, match_bg, prompt_fg, prompt_bg;
    unsigned short field_fg, field_bg, focus_fg, focus_bg;
};
extern struct DocumentPens NativeDocumentPens;
extern int NativeConsoleActive(void);
extern int NativeStatusRow(void);

#endif
