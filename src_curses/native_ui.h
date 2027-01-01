#ifndef ALYNX_NATIVE_UI_H
#define ALYNX_NATIVE_UI_H

#include <stddef.h>

#define KEY_NATIVE_ACTION 0513

enum ColourScheme {
    SCHEME_WORKBENCH, SCHEME_DARK_ANSI, SCHEME_ALYNX, COLOUR_SCHEME_COUNT
};

/* Intuition reserves menu item 63 for NOITEM. Leave room for commands. */
#define NATIVE_BOOKMARK_MAX 60
struct NativeBookmarks {
    int count;
    char *url[NATIVE_BOOKMARK_MAX];
    char label[NATIVE_BOOKMARK_MAX][65];
};

enum NativeAction {
    NATIVE_NONE, NATIVE_REFIT, NATIVE_ABOUT, NATIVE_QUIT, NATIVE_BACK,
    NATIVE_GOTO, NATIVE_RELOAD, NATIVE_FIND, NATIVE_WORKBENCH,
    NATIVE_OWN_SCREEN, NATIVE_PUBLIC_SCREEN, NATIVE_SCREEN_MODE, NATIVE_SAVE,
    NATIVE_HELP, NATIVE_CHOOSE_PUBLIC, NATIVE_PREV_PUBLIC, NATIVE_NEXT_PUBLIC,
    NATIVE_SEARCH, NATIVE_SEARCH_CONFIG, NATIVE_WARNING_DELAY, NATIVE_SCROLL,
    NATIVE_ACTIVATE_LINK, NATIVE_OPEN_FILE, NATIVE_HOME, NATIVE_SET_HOMEPAGE,
    NATIVE_FORWARD, NATIVE_MODE_FILTER, NATIVE_CLONE_WORKBENCH,
    NATIVE_COPY_LINK, NATIVE_DROP_FILE, NATIVE_RESET_WINDOW,
    NATIVE_BEEP, NATIVE_COPY_DOCUMENT, NATIVE_SCHEME_FIRST,
    NATIVE_SCHEME_LAST = NATIVE_SCHEME_FIRST + COLOUR_SCHEME_COUNT - 1,
    NATIVE_ADD_BOOKMARK, NATIVE_VIEW_BOOKMARK, NATIVE_BOOKMARK_FIRST,
    NATIVE_SEARCH_ENGINE_FIRST = NATIVE_BOOKMARK_FIRST + NATIVE_BOOKMARK_MAX
};

int NativeConsoleActive(void);
int NativeBookmarkLimit(void);
void NativeSetBookmarks(struct NativeBookmarks *items);
const char *NativeBookmarkURL(int index);
void NativeDrawText(int x, int baseline, const char *text, int count, unsigned long style);
int NativeScrollActive(void);
int NativeScrollTop(int *dragging);
void NativeUpdateScroll(int top, int total, int visible);
void NativeBrowserInput(int enabled);
void NativePanelReady(int selected);
#define NATIVE_HOVER 2
enum NativeAction NativeTakeAction(void);
int NativeTakeClickedLink(void);
int NativeRefit(void);
int NativeSwitchDisplay(enum NativeAction action, const char *name);
int NativeChooseScreenMode(void);
int NativeSelectPublic(enum NativeAction action);
int NativePrompt(const char *title, const char *accept, char *buffer, int size,
                 const char *const *history, int count, int paste_enabled);
struct _HTParentAnchor;
void NativeSetAddress(const char *address, struct _HTParentAnchor *anchor);
void NativeMarkLink(int row, int col, int length, int selected);
void NativeMarkField(int row, int col, int length, int active);
int NativeEditingForm(void);
int NativeTakeFieldOffset(int col);
void NativeStatusAt(int row);
void NativeQuestion(int waiting);
void NativeEditStatus(int row, int editing);
int NativeStatusEditing(void);
void NativeFormInput(int editing);
int NativeSaveSettings(void);
int NativeOpenPath(char *path, int size);
int NativeDownloadPath(const char *initial_drawer, const char *filename,
                       char *path, int size);
void NativeAbout(void);
void NativeSearchHelp(void);
void NativeWarningDelay(void);
void NativeMailAddress(const char *preview, const char *address, size_t length);

#endif
