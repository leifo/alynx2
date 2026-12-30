#ifndef ALYNX_NATIVE_ROLES_H
#define ALYNX_NATIVE_ROLES_H

/* In Intuition mode only, the three ANSI colour bits are available for
 * document roles. Leave both 0 and the reset colour (7) as normal text. */
enum NativeRole {
    DOC_NORMAL, DOC_HEADING, DOC_CODE, DOC_PRE, DOC_EM, DOC_QUOTE, DOC_STRONG
};
enum NativePen {
    PEN_HEADING = 4, PEN_CODE, PEN_EM, PEN_PRE_BG
};
extern int NativeDocumentColours;
extern int NativeConsoleActive(void);

#endif
