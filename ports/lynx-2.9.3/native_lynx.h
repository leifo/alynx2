#ifndef ALYNX_NATIVE_LYNX_H
#define ALYNX_NATIVE_LYNX_H

typedef struct _HTParentAnchor HTParentAnchor;
const char *NativeDocumentTitle(HTParentAnchor *anchor, const char **guide, const char **node);
extern char NativeStartfile[2048];
extern int NativeImplicitHome;
void NativeFileURL(char **target, const char *path);
int NativeBookmarkPath(char *out, int size, const char *page);
int NativePath(const char *name, char *out, int size);
const char *NativeHoverURL(int i);
void NativeStyleLink(int i, int selected);
int LYLinkAt(int row, int col);
int LYCanGoForward(void);
struct NativeBookmarks;
void NativeFreeBookmarks(struct NativeBookmarks *items);
void NativeInvalidateBookmarks(void);
char *HTUnEscape(char *text);

#define LY_WARNING_DELAY_MAX_MS 5000
#define LY_WARNING_DELAY_PREFS "ALynxWarningDelay"
extern int LYWarningDelayMs;
int LYSetWarningDelay(const char *text);

#endif
