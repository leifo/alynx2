
#ifndef LYHISTORY_H
#define LYHISTORY_H

#ifndef LYSTRUCTS_H
#include "LYStructs.h"
#endif /* LYSTRUCTS_H */

extern void push PARAMS((document *doc));
extern void pop PARAMS((document *doc));
extern void pop_num PARAMS((int number, document *doc));
extern void showhistory PARAMS((char **newfile));
extern void historytarget PARAMS((document *newdoc));
extern void LYCopyDocument(document *target, const document *source);
extern int LYHistoryPage(const char *title);
extern int LYCanGoForward(void);
extern int LYPeekForward(document *doc);
extern void LYRememberForward(const document *doc);
extern void LYCommitForward(const document *doc);
extern void LYClearForward(void);

#define HISTORY_PAGE_TITLE  "Lynx History Page"

#endif /* LYHISTORY_H */
