/* Intuition owns the chrome. The browser continues to render into Curses. */
#include "acurses.h"
#include "native_ui.h"
#include "native_clipboard.h"
#include "native_appicon.h"
#include "alynx_version.h"
#include "alynx_build.h"
#include "LYWebSearch.h"
#ifdef ALYNX_293
#include "native_lynx.h"
#else
#include "HTUtils.h"
#include "HTAnchor.h"
#include "HTParse.h"
#include "LYUtils.h"
#include "LYHistory.h"
#endif
#include <graphics/displayinfo.h>
#include <devices/inputevent.h>
#include <graphics/gfxbase.h>
#include <graphics/modeid.h>
#include <intuition/gadgetclass.h>
#include <intuition/icclass.h>
#include <intuition/imageclass.h>
#include <libraries/asl.h>
#include <libraries/gadtools.h>
#include <utility/hooks.h>
#include <proto/asl.h>
#include <proto/gadtools.h>
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>

#define PREFS_NAME "ALynxDisplay"
#define WINDOW_PREFS "ALynxWindow"
#define PUBLIC_WINDOW_PREFS "ALynxPublicWindow"
#define CLONE_WORKBENCH_PREFS_NAME "ALynxCloneWorkbenchMode"
#define MODE_FILTER_PREFS_NAME "ALynxOnly8BitModes"
#define SEARCH_PREFS_NAME "ALynxSearchEngine"
#define OPEN_PREFS_NAME "ALynxOpenDrawer"
#define DOWNLOAD_PREFS_NAME "ALynxDownloadDrawer"
#define DRAWER_SIZE 1024
#define PUBLIC_NAME_SIZE (MAXPUBSCREENNAME + 1)
#define BUTTON_COUNT 7
#define FORWARD_BUTTON 1
#define FORWARD_MENU_ITEM FULLMENUNUM(1, 1, NOSUB)
#ifdef ALYNX_293
#define SETTINGS_MENU 3
#else
#define SETTINGS_MENU 2
#endif
#define CLONE_WORKBENCH_MENU_ITEM FULLMENUNUM(SETTINGS_MENU, 4, 2)
#define MIN_CLIENT_WIDTH 288
#define MIN_CLIENT_HEIGHT 58
#define TEXT_LEFT_MARGIN 3
#define MAX_INDEXED_DEPTH 8
#define OWN_SCROLLBAR_WIDTH 11
#define OWN_SCROLL_GAP 1
#define OWN_ARROW_ABOVE_BAR 18
#define OWN_SCROLL_MIN_THUMB 8
#define SCROLLER_MAX 32767
#define TITLE_PART_SIZE 320
#define NEWMOUSE_WHEEL_UP 0x7a
#define NEWMOUSE_WHEEL_DOWN 0x7b
#define WHEEL_SCROLL_LINES 2

struct Library *AslBase;
struct Library *GadToolsBase;

int TextOriginX, TextOriginY;
#ifdef ALYNX_DOC_STYLES
#include "native_roles.h"
struct DocumentPens NativeDocumentPens;
#endif
UWORD NativeTextPen, NativeBackgroundPen, NativeSelectPen, NativeSelectTextPen;
UWORD NativeLinkPen, NativeEditPen, NativeEditTextPen;

struct NativeGadgets {
    struct NativeGadgets *next;
    struct Gadget *head;
    struct Gadget *buttons[BUTTON_COUNT];
    struct Gadget back_edge;
};

struct NativeDisplay {
    struct Screen *screen;
    struct Window *window;
    struct Menu *menu;
    struct NativeBookmarks *bookmarks;
    struct NativeGadgets *gadgets;
    struct NativeGadgets *retired_gadgets;
    struct DrawInfo *draw_info;
    struct RastPort styled;
    int styled_tried;
    struct Gadget *scrollbar, *scroll_arrows[2];
    APTR arrow_images[2];
    int scroll_total, scroll_visible, scroll_top;
    int scroller_total, scroller_visible, scroller_top;
    int scroller_dragging;
    int own_scroll_grab;  /* Pointer offset within the thumb plus one. */
    int own_arrow;        /* Captured direction (-1 up, +1 down), or zero. */
    int own_arrow_inside;
    APTR visual;
    enum NativeAction type;
    int display_cols, display_rows;
    int chrome_width, chrome_height;
    int forward_available;
    UWORD text_pen, background_pen, select_pen, select_text_pen;
    UWORD link_pen, edit_pen, edit_text_pen;
#ifdef ALYNX_DOC_STYLES
    ULONG initial_rgb[8 * 3];
    UWORD own_scroll_pen;
    struct DocumentPens doc;
#endif
};

static const struct TextAttr browser_font = {"topaz.font", 8, FS_NORMAL, FPF_ROMFONT};
static struct TextFont *font;
static struct NativeDisplay display;
static struct IBox workbench_box, public_box;
static ULONG own_mode = INVALID_ID;
static int clone_workbench_mode = TRUE;
static int only_8bit_modes = TRUE;
static char public_name[PUBLIC_NAME_SIZE];
static enum NativeAction pending_action;
#ifdef ALYNX_DOC_STYLES
static enum ColourScheme scheme = SCHEME_ALYNX;
#define BEEP_PREFS_NAME "ALynxBeepOnPrompt"
static int beep_on_prompt = 1;
static int clicked_col = -1;
#endif
static int browser_input, form_input, pending_refit;
static int status_editing;
static int pressed_link = -1, clicked_link = -1;
static char browser_title[2048] = ALYNX_DISPLAY_NAME;
static char open_drawer[DRAWER_SIZE];
static char download_drawer[DRAWER_SIZE];

#define ACTION(n) ((APTR)(ULONG)(n))
static const struct NewMenu primary_menu[] = {
    {NM_TITLE, "Project", NULL, 0, 0, NULL},
    {NM_ITEM, "Open File...", "O", 0, 0, ACTION(NATIVE_OPEN_FILE)},
    {NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL},
    {NM_ITEM, "About...", NULL, 0, 0, ACTION(NATIVE_ABOUT)},
    {NM_ITEM, "Help", NULL, 0, 0, ACTION(NATIVE_HELP)},
    {NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL},
    {NM_ITEM, "Quit", "Q", 0, 0, ACTION(NATIVE_QUIT)},
    {NM_TITLE, "Navigate", NULL, 0, 0, NULL},
    {NM_ITEM, "Back", "B", 0, 0, ACTION(NATIVE_BACK)},
    {NM_ITEM, "Next", "N", 0, 0, ACTION(NATIVE_FORWARD)},
    {NM_ITEM, "Reload", "R", 0, 0, ACTION(NATIVE_RELOAD)},
    {NM_ITEM, "Home", "H", 0, 0, ACTION(NATIVE_HOME)},
    {NM_ITEM, "Go to URL...", "G", 0, 0, ACTION(NATIVE_GOTO)},
#ifdef ALYNX_293
    {NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL},
    {NM_ITEM, "Copy Document Address", "C", 0, 0, ACTION(NATIVE_COPY_DOCUMENT)},
    {NM_ITEM, "Copy Link Address", "L", 0, 0, ACTION(NATIVE_COPY_LINK)},
#else
    {NM_ITEM, "Copy Link Address", "C", 0, 0, ACTION(NATIVE_COPY_LINK)},
#endif
    {NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL},
    {NM_ITEM, "Find in Page...", "F", 0, 0, ACTION(NATIVE_FIND)},
    {NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL},
    {NM_ITEM, "Search...", "S", 0, 0, ACTION(NATIVE_SEARCH)},
#ifdef ALYNX_293
    {NM_TITLE, "Bookmarks", NULL, 0, 0, NULL},
#if defined(ALYNX_LOCAL) && !defined(ALYNX_PPC_BOOKMARKS)
    {NM_ITEM, "Add Bookmark...", "A", NM_ITEMDISABLED, 0, ACTION(NATIVE_ADD_BOOKMARK)},
#else
    {NM_ITEM, "Add Bookmark...", "A", 0, 0, ACTION(NATIVE_ADD_BOOKMARK)},
#endif
    {NM_ITEM, "View Bookmarks", "V", 0, 0, ACTION(NATIVE_VIEW_BOOKMARK)},
#endif
};

static const struct NewMenu browser_menu[] = {
    {NM_TITLE, "Settings", NULL, 0, 0, NULL},
    {NM_ITEM, "Workbench Window", "1", CHECKIT, 6, ACTION(NATIVE_WORKBENCH)},
    {NM_ITEM, "Own Screen", "2", CHECKIT, 5, ACTION(NATIVE_OWN_SCREEN)},
    {NM_ITEM, "Public Screen", "3", CHECKIT, 3, ACTION(NATIVE_PUBLIC_SCREEN)},
    {NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL},
    {NM_ITEM, "Display Settings", NULL, 0, 0, NULL}
};

static struct Menu *create_browser_menu(int own, struct NativeBookmarks *items)
{
    struct NewMenu all[sizeof(primary_menu) / sizeof(*primary_menu) +
                       sizeof(browser_menu) / sizeof(*browser_menu) +
                       NATIVE_BOOKMARK_MAX + LY_WEB_SEARCH_MAX + 21];
    struct NewMenu *menus = all + sizeof(primary_menu) / sizeof(*primary_menu);
    struct NewMenu *next;
    static const struct NewMenu separator = {NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL};
    int count = LYWebSearchCount();
    ULONG engine_mask = (1UL << count) - 1;
    int i;

    memcpy(all, primary_menu, sizeof(primary_menu));
    if (items && items->count) {
        *menus++ = separator;
        for (i = 0; i < items->count; ++i) {
            *menus = separator;
            menus->nm_Label = (STRPTR)items->label[i];
            menus->nm_UserData = ACTION(NATIVE_BOOKMARK_FIRST + i);
            ++menus;
        }
    }
    next = menus + sizeof(browser_menu) / sizeof(*browser_menu);

    memcpy(menus, browser_menu, sizeof(browser_menu));
    *next++ = (struct NewMenu){NM_SUB, "Choose Screen Mode...", NULL, 0, 0,
                              ACTION(NATIVE_SCREEN_MODE)};
    *next++ = (struct NewMenu){NM_SUB, "Only 8-bit Modes", NULL,
                              CHECKIT | MENUTOGGLE | (only_8bit_modes ? CHECKED : 0), 0,
                              ACTION(NATIVE_MODE_FILTER)};
    *next++ = (struct NewMenu){NM_SUB, "Clone Workbench Mode", NULL,
                              CHECKIT | MENUTOGGLE, 0, ACTION(NATIVE_CLONE_WORKBENCH)};
    *next++ = (struct NewMenu){NM_SUB, "Choose Public Screen...", NULL, 0, 0,
                              ACTION(NATIVE_CHOOSE_PUBLIC)};
    *next++ = (struct NewMenu){NM_SUB, "Reset Window", NULL,
                              own ? NM_ITEMDISABLED : 0, 0, ACTION(NATIVE_RESET_WINDOW)};
#ifdef ALYNX_DOC_STYLES
    {
        static const char *const labels[] = {"Use WB Palette", "Dark ANSI", "ALynx"};
        *next++ = (struct NewMenu){NM_ITEM, "Colour Scheme", NULL, 0, 0, NULL};
        for (i = 0; i < COLOUR_SCHEME_COUNT; ++i)
            *next++ = (struct NewMenu){NM_SUB, (STRPTR)labels[i], NULL,
                CHECKIT | (i == scheme ? CHECKED : 0), ((1UL << COLOUR_SCHEME_COUNT) - 1) & ~(1UL << i),
                ACTION(NATIVE_SCHEME_FIRST + i)};
    }
#endif
    *next++ = (struct NewMenu){NM_ITEM, "Search Settings", NULL, 0, 0, NULL};
    for (i = 0; i < count; ++i) {
        *next++ = (struct NewMenu){
            NM_SUB, (STRPTR)LYWebSearchName(i), NULL,
            CHECKIT | (i == LYWebSearchCurrent() ? CHECKED : 0),
            engine_mask & ~(1UL << i), ACTION(NATIVE_SEARCH_ENGINE_FIRST + i)
        };
    }
    if (count)
        *next++ = (struct NewMenu){NM_SUB, NM_BARLABEL, NULL, 0, 0, NULL};
    *next++ = (struct NewMenu){NM_SUB, "Configure in lynx.cfg...", NULL, 0, 0,
                              ACTION(NATIVE_SEARCH_CONFIG)};
    *next++ = (struct NewMenu){NM_ITEM, "Other Settings", NULL, 0, 0, NULL};
    *next++ = (struct NewMenu){NM_SUB, "Set Homepage...", NULL, 0, 0,
                              ACTION(NATIVE_SET_HOMEPAGE)};
    *next++ = (struct NewMenu){NM_SUB, "Warning Delay...", NULL, 0, 0,
                              ACTION(NATIVE_WARNING_DELAY)};
#ifdef ALYNX_DOC_STYLES
    *next++ = (struct NewMenu){NM_SUB, "Beep on Prompt", NULL,
        CHECKIT | MENUTOGGLE | (beep_on_prompt ? CHECKED : 0), 0, ACTION(NATIVE_BEEP)};
#endif
    *next++ = (struct NewMenu){NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL};
    *next++ = (struct NewMenu){NM_ITEM, "Save Settings", NULL, 0, 0,
                              ACTION(NATIVE_SAVE)};
    *next = (struct NewMenu){NM_END, NULL, NULL, 0, 0, NULL};
    return CreateMenus(all, TAG_DONE);
}

static const WORD button_widths[] = {44, 44, 60, 60, 52, 104, 60};
static const char *button_names[] = {"_Back", "_Next", "_Find...", "_Reload",
                                    "_Home", "_Go to URL...", "_Search"};
static const UWORD button_ids[] = {NATIVE_BACK, NATIVE_FORWARD, NATIVE_FIND, NATIVE_RELOAD,
                                  NATIVE_HOME, NATIVE_GOTO, NATIVE_SEARCH};

static int button_row_width(int first, int end)
{
    int width = 3;
    int i;

    for (i = first; i < end; ++i)
        width += button_widths[i] + 3;
    return width;
}

static int button_area_width(const struct NativeDisplay *view)
{
    const struct Window *w = view->window;
    return w->Width - w->BorderLeft - w->BorderRight -
           (view->type == NATIVE_OWN_SCREEN ? OWN_SCROLLBAR_WIDTH : 0);
}

static int buttons_in_first_row(const struct NativeDisplay *view)
{
    return button_area_width(view) >= button_row_width(0, BUTTON_COUNT) ? BUTTON_COUNT : 4;
}

static int button_top(const struct NativeDisplay *view)
{
    const struct Window *w = view->window;
    int rows = buttons_in_first_row(view) == BUTTON_COUNT ? 1 : 2;
    return w->Height - w->BorderBottom - rows * (font->tf_YSize + 7);
}

static int scale_scroll(int value, int from, int to)
{
    if (value <= 0 || from <= 0 || to <= 0)
        return 0;
    if (value >= from)
        return to;
    if (from == to)
        return value;
    /* Round to the nearest pixel/line without depending on the 68k
       floating-point runtime. Keep ordinary documents on the 32-bit path. */
    if (from <= 65535 && to <= 65535)
        return ((unsigned long)value * to + from / 2) / from;
#ifdef __GNUC__
    return ((unsigned long long)value * to + from / 2) / from;
#else
    /* SAS/C has no 64-bit integer type. */
    return (int)((double)value * to / from + 0.5);
#endif
}

struct OwnScrollBox {
    int left, track, thumb, top;
    int arrows_top, split, end;
};

static struct OwnScrollBox own_scroll_box(const struct NativeDisplay *view)
{
    struct OwnScrollBox box;

    box.left = view->window->Width - OWN_SCROLLBAR_WIDTH;
    box.arrows_top = max(0, button_top(view) - OWN_ARROW_ABOVE_BAR);
    /* track is the exclusive bottom of the thumb area. */
    box.track = max(0, box.arrows_top - OWN_SCROLL_GAP);
    box.end = view->window->Height - view->window->BorderBottom;
    box.split = box.arrows_top + (box.end - box.arrows_top) / 2;
    box.thumb = min(box.track, max(OWN_SCROLL_MIN_THUMB,
        scale_scroll(view->scroll_visible, view->scroll_total, box.track)));
    box.top = scale_scroll(view->scroll_top, view->scroll_total - view->scroll_visible,
                           box.track - box.thumb);
    box.top = min(max(0, box.top), box.track - box.thumb);
    return box;
}

static UWORD own_scroll_colour(const struct NativeDisplay *view)
{
#ifdef ALYNX_DOC_STYLES
    return view->own_scroll_pen;
#else
    return view->select_pen != view->background_pen ? view->select_pen : view->text_pen;
#endif
}

static int pen_contrast(const struct NativeDisplay *view, UWORD a, UWORD b);

/* Share the exact bounds for drawing, pressing and cancelling at the edge. */
static int own_arrow_at(const struct OwnScrollBox *box, int x, int y)
{
    if (x < box->left || x >= box->left + OWN_SCROLLBAR_WIDTH ||
        y < box->arrows_top || y >= box->end)
        return 0;
    return y < box->split ? -1 : 1;
}

static void draw_own_arrow(const struct NativeDisplay *view,
                           const struct OwnScrollBox *box, int direction)
{
    struct RastPort *port = view->window->RPort;
    int left = box->left;
    int top = direction < 0 ? box->arrows_top : box->split;
    int end = direction < 0 ? box->split : box->end;
    int pressed = view->own_arrow == direction && view->own_arrow_inside;
    int center = left + OWN_SCROLLBAR_WIDTH / 2;
    int y = top + (end - top - 4) / 2 + pressed;
    UWORD face = view->background_pen, arrow = own_scroll_colour(view);
    UWORD shine = view->draw_info->dri_Pens[SHINEPEN];
    ULONG old_pen = GetAPen(port), old_mode = GetDrMd(port);
    int i;

    if (pressed) {
        face = arrow;
        arrow = pen_contrast(view, shine, face) > pen_contrast(view, view->text_pen, face)
              ? shine : view->text_pen;
    }
    SetDrMd(port, JAM2);
    SetAPen(port, face);
    RectFill(port, left, top, left + OWN_SCROLLBAR_WIDTH - 1, end - 1);
    DrawBevelBox(port, left, top, OWN_SCROLLBAR_WIDTH, end - top,
                 GT_VisualInfo, view->visual, GTBB_Recessed, pressed, TAG_DONE);
    SetAPen(port, arrow);
    for (i = 0; i < 4; ++i) {
        int row = y + (direction < 0 ? i : 3 - i);
        RectFill(port, center - i, row, center + i, row);
    }
    SetAPen(port, old_pen);
    SetDrMd(port, old_mode);
}

static void draw_own_scrollbar(const struct NativeDisplay *view, int redraw_buttons)
{
    struct OwnScrollBox box = own_scroll_box(view);
    struct RastPort *port = view->window->RPort;
    int right = view->window->Width - 1;
    ULONG old_pen = GetAPen(port);
    ULONG old_mode = GetDrMd(port);

    if (!box.track)
        return;
    SetDrMd(port, JAM2);
    SetAPen(port, view->background_pen);
    RectFill(port, box.left, 0, right, box.arrows_top - 1);
    if (view->scroll_visible < view->scroll_total) {
        SetAPen(port, own_scroll_colour(view));
        RectFill(port, box.left, box.top, right, box.top + box.thumb - 1);
        if (redraw_buttons) {
            draw_own_arrow(view, &box, -1);
            draw_own_arrow(view, &box, 1);
        }
    } else {
        RectFill(port, box.left, box.arrows_top, right, box.end - 1);
    }
    SetAPen(port, old_pen);
    SetDrMd(port, old_mode);
}

static void stop_own_scroll(void)
{
    if (display.own_scroll_grab || display.own_arrow) {
        if (display.own_arrow_inside) {
            struct OwnScrollBox box = own_scroll_box(&display);
            display.own_arrow_inside = 0;
            draw_own_arrow(&display, &box, display.own_arrow);
        }
        display.own_arrow = 0;
        display.own_scroll_grab = 0;
        display.scroller_dragging = 0;
#ifdef ALYNX_DOC_STYLES
        ReportMouse(browser_input, display.window);
#else
        ReportMouse(FALSE, display.window);
#endif
    }
}

static int read_grid(struct NativeDisplay *view, int *cols, int *rows)
{
    struct Window *w = view->window;
    int width = w->Width - w->BorderLeft - w->BorderRight - 6;
    int height = button_top(view) - w->BorderTop - 5;

    if (width < MIN_CLIENT_WIDTH - 6 || height < 5 * font->tf_YSize)
        return 0;
    if (view->type == NATIVE_OWN_SCREEN)
        width -= OWN_SCROLLBAR_WIDTH + 1; /* keep the text margin */
    *cols = min(MAXCOLS, width / font->tf_XSize);
    *rows = min(MAXLINES, height / font->tf_YSize);
    return 1;
}

static void update_checks(struct NativeDisplay *view)
{
    struct MenuItem *item = ItemAddress(view->menu, FULLMENUNUM(SETTINGS_MENU, 0, NOSUB));
    int i;

    for (i = 0; item && i < 3; ++i, item = item->NextItem) {
        if ((ULONG)GTMENUITEM_USERDATA(item) == (ULONG)view->type)
            item->Flags |= CHECKED;
        else
            item->Flags &= ~CHECKED;
    }
    item = ItemAddress(view->menu, CLONE_WORKBENCH_MENU_ITEM);
    if (item) {
        if (clone_workbench_mode)
            item->Flags |= CHECKED;
        else
            item->Flags &= ~CHECKED;
    }
}

static void update_forward(struct NativeDisplay *view)
{
    int available = LYCanGoForward();

    if (view->forward_available == available)
        return;
    view->forward_available = available;
    GT_SetGadgetAttrs(view->gadgets->buttons[FORWARD_BUTTON], view->window, NULL,
                      GA_Disabled, !available, TAG_DONE);
    if (available)
        OnMenu(view->window, FORWARD_MENU_ITEM);
    else
        OffMenu(view->window, FORWARD_MENU_ITEM);
}

#ifdef ALYNX_293
int NativeBookmarkLimit(void)
{
    struct Screen *s = display.screen;
    int rows = (s->Height - s->BarHeight - 12) / (s->RastPort.TxHeight + 3) - 2;
    return rows < 0 ? 0 : (rows > NATIVE_BOOKMARK_MAX ? NATIVE_BOOKMARK_MAX : rows);
}

const char *NativeBookmarkURL(int index)
{
    struct NativeBookmarks *items = display.bookmarks;
    return items && index >= 0 && index < items->count ? items->url[index] : NULL;
}

/* GadTools retains pointers to menu labels. Keep the old snapshot alive
 * until its replacement has been laid out and attached successfully. */
void NativeSetBookmarks(struct NativeBookmarks *items)
{
    struct Menu *old = display.menu, *menu;
    struct Screen *s = display.screen;
    int i, width = s->Width - 96;

    if (!items && !display.bookmarks)
        return;
    for (i = 0; items && i < items->count; ++i) {
        char *label = items->label[i];
        int n = strlen(label);
        while (n > 4 && TextLength(&s->RastPort, label, n) > width) {
            --n;
            strcpy(label + n - 3, "...");
        }
    }
    menu = create_browser_menu(display.type == NATIVE_OWN_SCREEN, items);
    if (menu && LayoutMenus(menu, display.visual, GTMN_NewLookMenus, TRUE, TAG_DONE)) {
        ClearMenuStrip(display.window);
        display.menu = menu;
        update_checks(&display);
        if (SetMenuStrip(display.window, menu)) {
            FreeMenus(old);
            NativeFreeBookmarks(display.bookmarks);
            display.bookmarks = items;
            display.forward_available = -1;
            update_forward(&display);
            return;
        }
        display.menu = old;
        SetMenuStrip(display.window, old);
    }
    if (menu)
        FreeMenus(menu);
    NativeFreeBookmarks(items);
}
#endif

static void draw_chrome(struct NativeDisplay *view)
{
    struct Window *w = view->window;
    int left = w->BorderLeft;
    int right = w->Width - w->BorderRight - 1;
    int bottom = w->Height - w->BorderBottom - 1;

    SetDrMd(w->RPort, JAM2);
    SetAPen(w->RPort, view->background_pen);
    RectFill(w->RPort, left, w->BorderTop, right, bottom);
    AddGList(w, view->gadgets->head, -1, -1, NULL);
    RefreshGList(view->gadgets->head, w, NULL, -1);
    if (view->type == NATIVE_OWN_SCREEN) {
        /* Prepend separately so FreeGadgets only frees the GadTools list. */
        AddGList(w, &view->gadgets->back_edge, 0, 1, NULL);
        draw_own_scrollbar(view, TRUE);
    }
    GT_RefreshWindow(w, NULL);
    view->forward_available = -1;
    update_forward(view);
    view->chrome_width = w->Width;
    view->chrome_height = w->Height;
}

static void free_gadget_lists(struct NativeGadgets *gadgets)
{
    while (gadgets) {
        struct NativeGadgets *next = gadgets->next;

        if (gadgets->head)
            FreeGadgets(gadgets->head);
        free(gadgets);
        gadgets = next;
    }
}

static void close_display(struct NativeDisplay *view)
{
    int i;

    if (view->styled.BitMap) {
        WaitBlit();
        FreeBitMap(view->styled.BitMap);
        view->styled.BitMap = NULL;
    }
    if (view->window) {
        if (view->menu)
            ClearMenuStrip(view->window);
        CloseWindow(view->window);
    }
    if (view->menu)
        FreeMenus(view->menu);
#ifdef ALYNX_293
    NativeFreeBookmarks(view->bookmarks);
#endif
    free_gadget_lists(view->gadgets);
    free_gadget_lists(view->retired_gadgets);
    if (view->scrollbar)
        DisposeObject(view->scrollbar);
    for (i = 0; i < 2; ++i) {
        if (view->scroll_arrows[i])
            DisposeObject(view->scroll_arrows[i]);
        if (view->arrow_images[i])
            DisposeObject(view->arrow_images[i]);
    }
    if (view->draw_info)
        FreeScreenDrawInfo(view->screen, view->draw_info);
    if (view->visual)
        FreeVisualInfo(view->visual);
    if (view->screen) {
        if (view->type == NATIVE_OWN_SCREEN)
            CloseScreen(view->screen);
        else
            UnlockPubScreen(NULL, view->screen);
    }
    memset(view, 0, sizeof(*view));
}

static ULONG workbench_display_id(void)
{
    ULONG id = INVALID_ID;
    struct Screen *wb = LockPubScreen("Workbench");

    if (wb) {
        id = GetVPModeID(&wb->ViewPort);
        UnlockPubScreen(NULL, wb);
    }
    return id;
}

static ULONG configured_own_mode(void)
{
    ULONG mode = clone_workbench_mode ? workbench_display_id() : own_mode;
    ULONG pal_hires = PAL_MONITOR_ID | HIRES_KEY;

    if (mode != INVALID_ID)
        return mode;
    return ModeNotAvailable(pal_hires) ? HIRES_KEY : pal_hires;
}

static ULONG screen_mode_depth(ULONG mode)
{
    struct DimensionInfo info;

    if (GetDisplayInfoData(NULL, (UBYTE *)&info, sizeof(info), DTAG_DIMS, mode))
        return info.MaxDepth;
    return 0;
}

/* ASL passes the display mode ID in A1. */
static ULONG filter_screen_mode(register ULONG mode __asm("a1"))
{
    ULONG depth = screen_mode_depth(mode);

    return depth > 0 && depth <= MAX_INDEXED_DEPTH;
}

static struct Screen *open_own_screen_depth(ULONG mode, ULONG depth)
{
    /* Default screen palette: grey, black, white, blue. */
    static const UWORD pens[] = {
        [DETAILPEN] = 0, [BLOCKPEN] = 1,
        [TEXTPEN] = 1, [SHINEPEN] = 2, [SHADOWPEN] = 1,
        [FILLPEN] = 3, [FILLTEXTPEN] = 1, [BACKGROUNDPEN] = 0,
        [HIGHLIGHTTEXTPEN] = 3,
        [BARDETAILPEN] = 1, [BARBLOCKPEN] = 2, [BARTRIMPEN] = 1,
        [BARTRIMPEN + 1] = 0xffff
    };

    return OpenScreenTags(NULL, SA_DisplayID, mode, SA_Depth, depth,
                          SA_Font, &browser_font, SA_Type, CUSTOMSCREEN,
                          depth >= 2 ? SA_Pens : TAG_IGNORE, pens,
                          SA_ShowTitle, TRUE, SA_Title, ALYNX_DISPLAY_NAME, TAG_DONE);
}

static struct Screen *open_own_screen(ULONG mode)
{
    struct Screen *screen;
    ULONG depth;

    if (mode == INVALID_ID || ModeNotAvailable(mode))
        return NULL;
    depth = screen_mode_depth(mode);
    /* RTG modes with a fixed high-color format need their own depth. */
    if (depth > MAX_INDEXED_DEPTH)
        return open_own_screen_depth(mode, depth);
    screen = open_own_screen_depth(mode, 3);
    if (!screen && depth && depth != 3)
        screen = open_own_screen_depth(mode, depth);
    return screen;
}

static struct Gadget *create_button_row(const struct NativeDisplay *view,
    struct NativeGadgets *gadgets, struct Gadget *previous, int first, int end, int top)
{
    const struct Window *w = view->window;
    int width = button_area_width(view);
    int spare = max(0, width - button_row_width(first, end));
    int left = w->BorderLeft + 3;
    struct NewGadget new_gadget;
    int i;

    memset(&new_gadget, 0, sizeof(new_gadget));
    new_gadget.ng_TopEdge = top;
    new_gadget.ng_Height = font->tf_YSize + 5;
    new_gadget.ng_TextAttr = (struct TextAttr *)&browser_font;
    new_gadget.ng_VisualInfo = view->visual;
    for (i = first; i < end && previous; ++i) {
        new_gadget.ng_LeftEdge = left + (spare * (i - first)) / (end - first);
        new_gadget.ng_GadgetText = button_names[i];
        new_gadget.ng_GadgetID = button_ids[i];
        new_gadget.ng_Width = button_widths[i];
        previous = CreateGadget(BUTTON_KIND, previous, &new_gadget,
                                GT_Underscore, '_', TAG_DONE);
        gadgets->buttons[i] = previous;
        left += button_widths[i] + 3;
    }
    return previous;
}

static struct NativeGadgets *create_gadgets(const struct NativeDisplay *view)
{
    struct NativeGadgets *gadgets = calloc(1, sizeof(*gadgets));
    struct Gadget *previous;
    int first_row = buttons_in_first_row(view);
    int top = button_top(view);

    if (!gadgets)
        return NULL;
    if (view->type == NATIVE_OWN_SCREEN) {
        struct Gadget *edge = &gadgets->back_edge;

        edge->TopEdge = view->window->BorderTop;
        edge->Width = TEXT_LEFT_MARGIN;
        edge->Height = top - edge->TopEdge;
        edge->Flags = GFLG_GADGHCOMP;
        edge->Activation = GACT_RELVERIFY;
        edge->GadgetType = GTYP_BOOLGADGET;
        edge->GadgetID = NATIVE_BACK;
    }
    previous = CreateContext(&gadgets->head);
    previous = create_button_row(view, gadgets, previous, 0, first_row, top);
    if (first_row < BUTTON_COUNT)
        previous = create_button_row(view, gadgets, previous, first_row, BUTTON_COUNT,
                                     top + font->tf_YSize + 7);
    if (previous)
        return gadgets;

    free_gadget_lists(gadgets);
    return NULL;
}

static int create_border_scrollbar(struct NativeDisplay *view)
{
    struct Window *w = view->window;
    struct Gadget *gadget, *previous;
    const ULONG images[] = {UPIMAGE, DOWNIMAGE};
    ULONG heights[2];
    int bottom = w->BorderBottom;
    int top = w->BorderTop + 1;
    int left = 2 - w->BorderRight;
    int width = w->BorderRight - 4;
    int i;

    if (width <= 0)
        return 0;
    for (gadget = w->FirstGadget; gadget; gadget = gadget->NextGadget) {
        if ((gadget->GadgetType & (GTYP_SYSGADGET | GTYP_SYSTYPEMASK)) ==
            (GTYP_SYSGADGET | GTYP_SIZING)) {
            bottom = max(bottom, gadget->Height);
            break;
        }
    }
    for (i = 0; i < 2; ++i) {
        view->arrow_images[i] = NewObject(NULL, SYSICLASS,
            SYSIA_DrawInfo, view->draw_info, SYSIA_Which, images[i],
            IA_Width, width, TAG_DONE);
        if (!view->arrow_images[i] ||
            !GetAttr(IA_Height, view->arrow_images[i], &heights[i]))
            return 0;
    }
    bottom += heights[0] + heights[1];
    previous = view->scrollbar = NewObject(NULL, PROPGCLASS,
        GA_ID, NATIVE_SCROLL, GA_RightBorder, TRUE,
        GA_RelRight, left, GA_Width, width, GA_Top, top,
        GA_RelHeight, -(top + bottom + 1),
        PGA_Freedom, FREEVERT, PGA_NewLook, TRUE, PGA_Borderless, TRUE,
        PGA_Total, 1, PGA_Visible, 1, GA_Disabled, TRUE, GA_RelVerify, TRUE,
        ICA_TARGET, ICTARGET_IDCMP, TAG_DONE);
    if (!previous)
        return 0;
    for (i = 0; i < 2; ++i) {
        previous = view->scroll_arrows[i] = NewObject(NULL, BUTTONGCLASS,
            GA_Previous, previous, GA_RightBorder, TRUE,
            GA_RelRight, left, GA_RelBottom, -bottom,
            GA_Width, width, GA_Height, heights[i], GA_Image, view->arrow_images[i],
            GA_RelVerify, TRUE, GA_Disabled, TRUE, TAG_DONE);
        if (!previous)
            return 0;
        bottom -= heights[i];
    }
    return 1;
}

static int pen_luminance(const struct NativeDisplay *view, UWORD pen)
{
    ULONG rgb = GetRGB4(view->screen->ViewPort.ColorMap, pen);
    return 3 * ((rgb >> 8) & 15) + 6 * ((rgb >> 4) & 15) + (rgb & 15);
}

static int pen_contrast(const struct NativeDisplay *view, UWORD a, UWORD b)
{
    return abs(pen_luminance(view, a) - pen_luminance(view, b));
}

static void choose_text_pens(struct NativeDisplay *view, const struct DrawInfo *info)
{
    const UWORD *pens = info->dri_Pens;
    int i;
    const UWORD accent[] = {pens[HIGHLIGHTTEXTPEN], pens[FILLPEN], pens[SHINEPEN]};

    view->link_pen = view->text_pen;
    for (i = 0; i < (int)(sizeof(accent) / sizeof(*accent)); ++i) {
        if (accent[i] != view->text_pen &&
            accent[i] != pens[SHINEPEN] &&
            pen_contrast(view, accent[i], view->background_pen) >= 25) {
            view->link_pen = accent[i];
            break;
        }
    }

    view->edit_pen = view->text_pen;
    view->edit_text_pen = view->background_pen;
    if (view->edit_pen != view->select_pen &&
        pen_contrast(view, view->edit_pen, view->edit_text_pen) >= 35)
        return;

    for (i = 0; i < (int)(sizeof(accent) / sizeof(*accent)); ++i) {
        UWORD background = accent[i];
        UWORD foreground = pen_contrast(view, background, view->text_pen) >=
                           pen_contrast(view, background, view->background_pen)
                           ? view->text_pen : view->background_pen;
        if (background != view->background_pen && background != view->select_pen &&
            pen_contrast(view, background, foreground) >= 35) {
            view->edit_pen = background;
            view->edit_text_pen = foreground;
            break;
        }
    }
    if (view->edit_pen == view->select_pen &&
        view->edit_text_pen == view->select_text_pen) {
        view->edit_pen = view->select_text_pen;
        view->edit_text_pen = view->select_pen;
    }
}

#ifdef ALYNX_DOC_STYLES
#include "native_colours.inc"
#endif

/* Store outer pixel coordinates, including the Intuition borders. A zero
 * width requests the standard layout, recomputed on the target screen. */
static struct IBox default_box(const struct Screen *screen, int full)
{
    struct IBox box;
    box.Left = 0;
    box.Top = screen->BarHeight + 1;
    box.Width = full ? screen->Width : min(680, screen->Width);
    box.Height = screen->Height - box.Top;
    if (!full)
        box.Height = min(280, box.Height);
    return box;
}

static void read_window_box(const char *name, struct IBox *box)
{
    char buf[32], *p = buf, *end;
    long v[4];
    int i, length = GetVar(name, buf, sizeof(buf), GVF_GLOBAL_ONLY);

    box->Width = 0;
    if (length <= 0 || length >= (int)sizeof(buf) - 1)
        return;
    buf[length] = '\0';
    for (i = 0; i < 4; ++i) {
        v[i] = strtol(p, &end, 10);
        if (end == p || v[i] < 0 || v[i] > 32767 ||
            (i < 3 ? *end != ' ' : *end != '\0'))
            return;
        p = end + 1;
    }
    box->Left = v[0];
    box->Top = v[1];
    box->Width = v[2];
    box->Height = v[3];
}

static int save_window_box(void)
{
    struct Window *w = display.window;
    int wb = display.type == NATIVE_WORKBENCH;
    struct IBox *saved = wb ? &workbench_box : &public_box;
    struct IBox box;
    char buf[32];
    int length;

    if (display.type == NATIVE_OWN_SCREEN)
        return 1;
    box = default_box(display.screen, FALSE);
    if (w->LeftEdge == box.Left && w->TopEdge == box.Top &&
        w->Width == box.Width && w->Height == box.Height) {
        box.Width = 0;
        length = sprintf(buf, "default");
    } else {
        box.Left = w->LeftEdge;
        box.Top = w->TopEdge;
        box.Width = w->Width;
        box.Height = w->Height;
        length = sprintf(buf, "%d %d %d %d", (int)box.Left, (int)box.Top,
                         (int)box.Width, (int)box.Height);
    }
    if (!SetVar(wb ? WINDOW_PREFS : PUBLIC_WINDOW_PREFS, buf, length,
                GVF_GLOBAL_ONLY | GVF_SAVE_VAR))
        return 0;
    *saved = box;
    return 1;
}

static void reset_window(void)
{
    struct IBox box;

    if (display.type == NATIVE_OWN_SCREEN)
        return;
    box = default_box(display.screen, FALSE);
    if (display.type == NATIVE_WORKBENCH)
        workbench_box.Width = 0;
    else
        public_box.Width = 0;
    /* Intuition reports the new size asynchronously. Use the same refit
     * path as dragging the size gadget, without reloading the document. */
    ChangeWindowBox(display.window, box.Left, box.Top, box.Width, box.Height);
}

static int try_window(struct NativeDisplay *view, const struct IBox *box)
{
    struct Window *w;
    int own = view->type == NATIVE_OWN_SCREEN;
    int width = view->screen->Width;
    int height = view->screen->Height;
    int min_width = min(width, MIN_CLIENT_WIDTH + 32);
    int min_height = min(height - view->screen->BarHeight - 1,
                         MIN_CLIENT_HEIGHT + 35 + font->tf_YSize + 7);

    if (box->Left < 0 || box->Top < 0 || box->Width < min_width ||
        box->Height < min_height || box->Left > width - box->Width ||
        box->Top > height - box->Height)
        return 0;
    view->window = w = OpenWindowTags(NULL,
        own ? WA_CustomScreen : WA_PubScreen, view->screen,
        WA_Left, box->Left, WA_Top, box->Top,
        WA_Width, box->Width,
        WA_Height, box->Height,
        WA_MinWidth, min_width,
        WA_MinHeight, min_height,
        WA_MaxWidth, (ULONG)-1, WA_MaxHeight, (ULONG)-1,
        WA_Title, own ? NULL : browser_title,
        own ? WA_ScreenTitle : TAG_IGNORE, browser_title,
        WA_Activate, TRUE, WA_Borderless, own, WA_DragBar, !own,
        WA_DepthGadget, !own, WA_CloseGadget, !own, WA_SizeGadget, !own,
        WA_SizeBRight, !own, WA_SmartRefresh, TRUE,
        WA_NewLookMenus, TRUE,
        WA_IDCMP, IDCMP_RAWKEY | IDCMP_MENUPICK | IDCMP_CLOSEWINDOW |
                  IDCMP_NEWSIZE | IDCMP_REFRESHWINDOW |
#ifdef ALYNX_DOC_STYLES
                  IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW |
                  IDCMP_MOUSEMOVE | IDCMP_MOUSEBUTTONS |
                  (own ? IDCMP_GADGETUP
#else
                  (own ? IDCMP_GADGETUP | IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE |
                         IDCMP_INACTIVEWINDOW
#endif
                       : IDCMP_IDCMPUPDATE | SCROLLERIDCMP | ARROWIDCMP),
        TAG_DONE);
    if (!w)
        return 0;
    if (read_grid(view, &view->display_cols, &view->display_rows))
        return 1;
    CloseWindow(w);
    view->window = NULL;
    return 0;
}

static int open_fitting_window(struct NativeDisplay *view)
{
    struct IBox full = default_box(view->screen, TRUE);
    struct IBox normal = default_box(view->screen, FALSE);
    const struct IBox *saved = view->type == NATIVE_WORKBENCH ?
                               &workbench_box : &public_box;

    if (full.Width < MIN_CLIENT_WIDTH || full.Height < MIN_CLIENT_HEIGHT)
        return 0;
    if (view->type == NATIVE_OWN_SCREEN)
        return try_window(view, &full);
    if (saved->Width && try_window(view, saved))
        return 1;
    if (try_window(view, &normal))
        return 1;
    return (normal.Width != full.Width || normal.Height != full.Height) &&
           try_window(view, &full);
}

static int open_display(struct NativeDisplay *view, enum NativeAction type,
                        ULONG mode, const char *name)
{
    const int own = type == NATIVE_OWN_SCREEN;
    struct DrawInfo *info;
    struct Window *w;

    memset(view, 0, sizeof(*view));
    view->type = type;
    if (type == NATIVE_PUBLIC_SCREEN && (!name || !*name))
        return 0;
    view->screen = own ? open_own_screen(mode)
                       : LockPubScreen(type == NATIVE_PUBLIC_SCREEN ? name : "Workbench");
    if (!view->screen)
        return 0;
    view->visual = GetVisualInfo(view->screen, TAG_DONE);
    if (!view->visual)
        goto failed;
    info = view->draw_info = GetScreenDrawInfo(view->screen);
    if (!info)
        goto failed;
#ifdef ALYNX_DOC_STYLES
    configure_colours(view, TRUE);
#else
    view->text_pen = info->dri_Pens[TEXTPEN];
    view->background_pen = info->dri_Pens[BACKGROUNDPEN];
    view->select_pen = info->dri_Pens[FILLPEN];
    view->select_text_pen = info->dri_Pens[FILLTEXTPEN];
    choose_text_pens(view, info);
#endif

    if (!open_fitting_window(view))
        goto failed;
    w = view->window;
    SetFont(w->RPort, font);
    SetBPen(w->RPort, view->background_pen);
    view->gadgets = create_gadgets(view);
    if (!view->gadgets || (!own && !create_border_scrollbar(view)))
        goto failed;
    view->menu = create_browser_menu(own, NULL);
    if (!view->menu || !LayoutMenus(view->menu, view->visual, GTMN_NewLookMenus, TRUE, TAG_DONE))
        goto failed;
    update_checks(view);
    if (!SetMenuStrip(w, view->menu))
        goto failed;
    if (!own) {
        AddGList(w, view->scrollbar, 0, 3, NULL);
        RefreshGList(view->scrollbar, w, NULL, 3);
    }
    draw_chrome(view);
    return 1;

failed:
    close_display(view);
    return 0;
}

static void install_display(void)
{
#ifdef ALYNX_293
    NativeInvalidateBookmarks();
#endif
    CursesScreen = display.screen;
    CursesWindow = display.window;
    RPort = display.window->RPort;
    VPort = &display.screen->ViewPort;
    TextOriginX = display.window->BorderLeft + TEXT_LEFT_MARGIN;
    TextOriginY = display.window->BorderTop + 2;
    FontWidth = font->tf_XSize;
    FontHeight = font->tf_YSize;
    FontBase = font->tf_Baseline;
#ifdef ALYNX_DOC_STYLES
    NativeDocumentPens = display.doc;
#endif
    NativeTextPen = display.text_pen;
    NativeBackgroundPen = display.background_pen;
    NativeSelectPen = display.select_pen;
    NativeSelectTextPen = display.select_text_pen;
    NativeLinkPen = display.link_pen;
    NativeEditPen = display.edit_pen;
    NativeEditTextPen = display.edit_text_pen;
    LCursorLine = LCursorCol = -1;
}

/* Soft bold and italic can paint outside the nominal Topaz cells.
 * Curses tracks only those cells, so clip these runs to their advance
 * width before they reach the window. Keep plain and link text direct. */
#define STYLE_CELLS 32
void NativeDrawText(int x, int baseline, const char *text, int count, ULONG style)
{
    struct RastPort *rp = &display.styled;

    if (style & (FSF_BOLD | FSF_ITALIC)) {
        if (!display.styled_tried) {
            display.styled_tried = TRUE;
            InitRastPort(rp);
            rp->BitMap = AllocBitMap((STYLE_CELLS + 2) * FontWidth, FontHeight,
                GetBitMapAttr(RPort->BitMap, BMA_DEPTH), 0, RPort->BitMap);
            if (rp->BitMap) {
                SetFont(rp, font);
                SetDrMd(rp, JAM2);
            }
        }
        if (rp->BitMap) {
            ULONG fg = GetAPen(RPort), bg = GetBPen(RPort);
            SetBPen(rp, bg);
            SetSoftStyle(rp, style, ~0L);
            while (count > 0) {
                int cells = min(count, STYLE_CELLS);
                int width = cells * FontWidth;
                /* Leave a spare cell on each side for overhang. */
                SetAPen(rp, bg);
                RectFill(rp, 0, 0, width + 2 * FontWidth - 1, FontHeight - 1);
                SetAPen(rp, fg);
                Move(rp, FontWidth, FontBase);
                Text(rp, text, cells);
                BltBitMapRastPort(rp->BitMap, FontWidth, 0, RPort, x,
                                 baseline - FontBase, width, FontHeight, 0xc0);
                x += width;
                text += cells;
                count -= cells;
            }
            return;
        }
        /* Low memory: keep the text readable without risking spill. */
        style &= ~(FSF_BOLD | FSF_ITALIC);
    }
    SetSoftStyle(RPort, style, ~0L);
    Move(RPort, x, baseline);
    Text(RPort, text, count);
}

int NativeConsoleActive(void)
{
    return CursesType == CUST_CURSES && CursesWindow != NULL;
}

int NativeScrollActive(void)
{
    return display.type == NATIVE_OWN_SCREEN || display.scrollbar != NULL;
}

void NativeUpdateScroll(int top, int total, int visible)
{
    int total_units, visible_units, top_units;
    int was_disabled = display.scroll_total == display.scroll_visible;

    if (!NativeScrollActive())
        return;
    total = max(1, total);
    visible = min(max(1, visible), total);
    top = min(max(0, top), total - visible);
    display.scroll_top = top;
    total_units = min(total, SCROLLER_MAX);
    visible_units = max(1, scale_scroll(visible, total, total_units));
    top_units = scale_scroll(top, total - visible, total_units - visible_units);
    if (total == display.scroll_total && visible == display.scroll_visible &&
        top_units == display.scroller_top)
        return;
    display.scroll_total = total;
    display.scroll_visible = visible;
    display.scroller_total = total_units;
    display.scroller_visible = visible_units;
    display.scroller_top = top_units;
    if (display.type == NATIVE_OWN_SCREEN) {
        if (visible == total)
            stop_own_scroll();
        draw_own_scrollbar(&display, was_disabled);
        return;
    }
    SetGadgetAttrs(display.scrollbar, display.window, NULL,
        PGA_Total, total_units, PGA_Visible, visible_units, PGA_Top, top_units,
        GA_Disabled, visible == total, TAG_DONE);
    if (was_disabled != (visible == total)) {
        SetGadgetAttrs(display.scroll_arrows[0], display.window, NULL,
            GA_Disabled, visible == total, TAG_DONE);
        SetGadgetAttrs(display.scroll_arrows[1], display.window, NULL,
            GA_Disabled, visible == total, TAG_DONE);
    }
}

int NativeScrollTop(int *dragging)
{
    *dragging = display.scroller_dragging;
    return display.scroll_top;
}

static enum NativeAction parse_startup(const char *terminal, char *name, ULONG *mode)
{
    char *end;
    ULONG value;

    if (!stricmp(terminal, "window"))
        return NATIVE_WORKBENCH;
    if (strnicmp(terminal, "screen", 6))
        return NATIVE_NONE;
    terminal += 6;
    if (!*terminal)
        return NATIVE_OWN_SCREEN;
    if (*terminal != ' ' && *terminal != '=')
        return NATIVE_NONE;
    while (*terminal == ' ' || *terminal == '=')
        ++terminal;
    if (!*terminal)
        return NATIVE_OWN_SCREEN;
    value = strtoul(terminal, &end, 16);
    if (end != terminal && !*end) {
        *mode = value;
        return NATIVE_OWN_SCREEN;
    }
    strncpy(name, terminal, PUBLIC_NAME_SIZE - 1);
    return NATIVE_PUBLIC_SCREEN;
}

/* Return zero for ANSI, positive for native display, negative on failure. */
int NativeOpen(const char *terminal)
{
    enum NativeAction type = NATIVE_OWN_SCREEN;
    char prefs[PUBLIC_NAME_SIZE + 32];
    char search_engine[LY_WEB_SEARCH_NAME_SIZE];
    ULONG saved_mode, requested_mode = INVALID_ID;
    unsigned saved_type;
    char name[PUBLIC_NAME_SIZE] = "";
    int length;

    length = GetVar(LY_WARNING_DELAY_PREFS, prefs, sizeof(prefs), GVF_GLOBAL_ONLY);
    if (length > 0 && length < (int)sizeof(prefs)) {
        prefs[length] = '\0';
        LYSetWarningDelay(prefs);
    }
#ifdef ALYNX_DOC_STYLES
    read_scheme();
    length = GetVar(BEEP_PREFS_NAME, prefs, sizeof(prefs), GVF_GLOBAL_ONLY);
    beep_on_prompt = length != 1 || prefs[0] != '0';
#endif
    length = GetVar(MODE_FILTER_PREFS_NAME, prefs, sizeof(prefs), GVF_GLOBAL_ONLY);
    only_8bit_modes = length != 1 || prefs[0] != '0';
    length = GetVar(CLONE_WORKBENCH_PREFS_NAME, prefs, sizeof(prefs), GVF_GLOBAL_ONLY);
    clone_workbench_mode = length != 1 || prefs[0] != '0';

    /* Older settings put the public screen name after a newline.
     * GetVar in text mode stops at that newline. */
    length = GetVar(PREFS_NAME, prefs, sizeof(prefs),
                    GVF_GLOBAL_ONLY | GVF_BINARY_VAR);
    if (length > 0 && length < (int)sizeof(prefs)) {
        int offset = 0;

        prefs[length] = '\0';
        if (sscanf(prefs, "%u %lx%n", &saved_type, &saved_mode, &offset) == 2 &&
            (saved_type == NATIVE_WORKBENCH || saved_type == NATIVE_OWN_SCREEN ||
             saved_type == NATIVE_PUBLIC_SCREEN)) {
            own_mode = saved_mode;
            public_name[0] = '\0';
            if ((prefs[offset] == '\n' || prefs[offset] == ' ') &&
                strlen(prefs + offset + 1) < sizeof(public_name))
                strcpy(public_name, prefs + offset + 1);
            if (!*terminal) {
                type = (enum NativeAction)saved_type;
                if (type == NATIVE_PUBLIC_SCREEN)
                    strcpy(name, public_name);
            }
        }
    }
    if (*terminal) {
        type = parse_startup(terminal, name, &requested_mode);
        if (requested_mode != INVALID_ID) {
            own_mode = requested_mode;
            clone_workbench_mode = FALSE;
        }
    }
    if (type == NATIVE_NONE)
        return 0;

    read_window_box(WINDOW_PREFS, &workbench_box);
    read_window_box(PUBLIC_WINDOW_PREFS, &public_box);
    length = GetVar(SEARCH_PREFS_NAME, search_engine, sizeof(search_engine), GVF_GLOBAL_ONLY);
    if (length > 0 && length < (int)sizeof(search_engine)) {
        search_engine[length] = '\0';
        LYWebSearchSelectName(search_engine);
    }
    length = GetVar(OPEN_PREFS_NAME, open_drawer, sizeof(open_drawer),
                    GVF_GLOBAL_ONLY);
    if (length > 0 && length < (int)sizeof(open_drawer))
        open_drawer[length] = '\0';
    else
        *open_drawer = '\0';
    length = GetVar(DOWNLOAD_PREFS_NAME, download_drawer, sizeof(download_drawer),
                    GVF_GLOBAL_ONLY);
    if (length > 0 && length < (int)sizeof(download_drawer))
        download_drawer[length] = '\0';
    else
        *download_drawer = '\0';

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 39);
    GadToolsBase = OpenLibrary("gadtools.library", 39);
    if (!IntuitionBase || !GfxBase || !GadToolsBase)
        return -1;
    font = OpenFont((struct TextAttr *)&browser_font);
    ioreq.io_Message.mn_Length = sizeof(ioreq);
    if (!font || OpenDevice("console.device", -1, (struct IORequest *)&ioreq, 0))
        return -1;
#ifdef __GNUC__
    ConsoleDevice = ioreq.io_Device;
#else
    ConsoleDevice = (struct Library *)ioreq.io_Device;
#endif
    CursesType = CUST_CURSES;
    if (!open_display(&display, type,
                      type == NATIVE_OWN_SCREEN ? configured_own_mode() : INVALID_ID, name)) {
        if (type == NATIVE_WORKBENCH ||
            !open_display(&display, NATIVE_WORKBENCH, INVALID_ID, NULL))
            return -1;
        fprintf(stderr, ALYNX_DISPLAY_NAME ": Requested screen unavailable. Using Workbench Window.\n");
    }
    if (display.type == NATIVE_PUBLIC_SCREEN)
        strcpy(public_name, name);
    install_display();
    COLS = display.display_cols;
    LINES = display.display_rows;
    NativeAppIconOpen();
    ScreenToFront(CursesScreen);
    return 1;
}

void NativeClose(void)
{
    NativeAppIconClose();
    close_display(&display);
    CursesWindow = NULL;
    CursesScreen = NULL;
    RPort = NULL;
    VPort = NULL;
    if (ConsoleDevice) {
        CloseDevice((struct IORequest *)&ioreq);
        ConsoleDevice = NULL;
    }
    if (font) {
        CloseFont(font);
        font = NULL;
    }
    if (AslBase) {
        CloseLibrary(AslBase);
        AslBase = NULL;
    }
    if (GadToolsBase) {
        CloseLibrary(GadToolsBase);
        GadToolsBase = NULL;
    }
}

static int switch_display(enum NativeAction type, ULONG mode, const char *name)
{
    struct NativeDisplay next;
    struct NativeDisplay old;

    if (!open_display(&next, type, mode, name)) {
        update_checks(&display);
        ActivateWindow(display.window);
        return -1;
    }
    if (ResizeCursesGrid(next.display_cols, next.display_rows) < 0) {
        close_display(&next);
        update_checks(&display);
        ActivateWindow(display.window);
        return -1;
    }

    old = display;
    display = next;
    close_display(&old);
    install_display();
    ScreenToFront(display.screen);
    ActivateWindow(display.window);
    pending_refit = 0;
    return 1;
}

int NativeSwitchDisplay(enum NativeAction action, const char *name)
{
    ULONG mode = action == NATIVE_OWN_SCREEN ? configured_own_mode() : INVALID_ID;
    int result;

    update_checks(&display);
    if ((action == display.type &&
         (action == NATIVE_WORKBENCH ||
          (action == NATIVE_PUBLIC_SCREEN && name && !stricmp(name, public_name)) ||
          (action == NATIVE_OWN_SCREEN && mode == GetVPModeID(&display.screen->ViewPort)))) ||
        (action == NATIVE_PUBLIC_SCREEN &&
         (!name || !*name || strlen(name) >= sizeof(public_name))))
        return 0;
    result = switch_display(action, mode, name);
    if (result > 0 && action == NATIVE_PUBLIC_SCREEN && name != public_name)
        strcpy(public_name, name);
    return result;
}

enum PromptID { PROMPT_FIELD = 1, PROMPT_ACCEPT, PROMPT_CANCEL,
                PROMPT_PREV, PROMPT_NEXT, PROMPT_PASTE };

struct NativePromptDialog {
    struct Window *window;
    struct Gadget *gadgets;
    struct Gadget *last;
    struct Gadget *field;
};

static struct Gadget *prompt_gadget(struct NativePromptDialog *dialog,
                                     UWORD kind, UWORD id, const char *label,
                                     int left, int top, int width, int height,
                                     struct TagItem *tags)
{
    struct NewGadget gadget;

    if (!dialog->last)
        return NULL;
    memset(&gadget, 0, sizeof(gadget));
    gadget.ng_LeftEdge = dialog->window->BorderLeft + left;
    gadget.ng_TopEdge = dialog->window->BorderTop + top;
    gadget.ng_Width = width;
    gadget.ng_Height = height;
    gadget.ng_GadgetText = (STRPTR)label;
    gadget.ng_TextAttr = (struct TextAttr *)&browser_font;
    gadget.ng_GadgetID = id;
    gadget.ng_VisualInfo = display.visual;
    dialog->last = CreateGadgetA(kind, dialog->last, &gadget, tags);
    return dialog->last;
}

static void paste_into_prompt(struct NativePromptDialog *dialog, int size)
{
    char *text = malloc(size);

    if (text && NativePasteLine(text, size))
        GT_SetGadgetAttrs(dialog->field, dialog->window, NULL,
                          GTST_String, text, TAG_DONE);
    else
        DisplayBeep(display.screen);
    free(text);
    ActivateGadget(dialog->field, dialog->window, NULL);
}

static int run_prompt(const char *title, const char *accept, char *buffer,
                      int size, const char *const *items, int count,
                      int selected, int paste_enabled)
{
    struct NativePromptDialog dialog;
    struct IntuiMessage *message;
    struct List labels;
    struct Node *nodes = NULL;
    int list_mode = buffer == NULL;
    int paste_space = paste_enabled ? 65 : 0;
    int width = min(436, display.screen->Width - 8);
    int line_height = font->tf_YSize + 6;
    int visible_rows = min(8, max(2, (display.screen->Height -
                                     display.screen->BarHeight - 48) / line_height));
    int field_height = (list_mode ? visible_rows : 1) * line_height;
    int buttons_y = field_height + 13;
    int inner_height = buttons_y + line_height + 5;
    int height = inner_height + display.screen->BarHeight + display.screen->WBorBottom;
    int finished = 0, result = -2;
    int focus_field = !list_mode;
    struct TagItem field_tags[5] = {{TAG_DONE, 0}, {TAG_DONE, 0},
                                    {TAG_DONE, 0}, {TAG_DONE, 0}, {TAG_DONE, 0}};
    int i;

    memset(&dialog, 0, sizeof(dialog));
    if (list_mode) {
        nodes = calloc(count, sizeof(*nodes));
        if (!nodes)
            return -2;
        NewList(&labels);
        for (i = 0; i < count; ++i) {
            nodes[i].ln_Name = (STRPTR)items[i];
            AddTail(&labels, &nodes[i]);
        }
        field_tags[0].ti_Tag = GTLV_Labels;
        field_tags[0].ti_Data = (ULONG)&labels;
        field_tags[1].ti_Tag = GTLV_ShowSelected;
        field_tags[1].ti_Data = 0;
        field_tags[2].ti_Tag = GTLV_Selected;
        field_tags[2].ti_Data = selected;
        field_tags[3].ti_Tag = GTLV_MakeVisible;
        field_tags[3].ti_Data = selected;
    } else {
        field_tags[0].ti_Tag = GTST_String;
        field_tags[0].ti_Data = (ULONG)buffer;
        field_tags[1].ti_Tag = GTST_MaxChars;
        field_tags[1].ti_Data = size - 1;
    }

    dialog.window = OpenWindowTags(NULL,
        display.type == NATIVE_OWN_SCREEN ? WA_CustomScreen : WA_PubScreen,
        display.screen,
        WA_Left, (display.screen->Width - width) / 2,
        WA_Top, max(0, (display.screen->Height - height) / 2),
        WA_Width, width, WA_InnerHeight, inner_height,
        WA_Title, title, WA_DragBar, TRUE, WA_CloseGadget, TRUE,
        WA_Activate, TRUE, WA_AutoAdjust, TRUE, WA_SmartRefresh, TRUE,
        WA_IDCMP, IDCMP_CLOSEWINDOW | IDCMP_RAWKEY | IDCMP_REFRESHWINDOW |
                  (list_mode ? LISTVIEWIDCMP : STRINGIDCMP | IDCMP_ACTIVEWINDOW) |
                  BUTTONIDCMP,
        TAG_DONE);
    if (!dialog.window)
        goto done;
    dialog.last = CreateContext(&dialog.gadgets);
    width = dialog.window->Width - dialog.window->BorderLeft - dialog.window->BorderRight;
    if (dialog.window->BorderTop + buttons_y + line_height + dialog.window->BorderBottom >
        dialog.window->Height)
        goto done;
    dialog.field = prompt_gadget(&dialog, list_mode ? LISTVIEW_KIND : STRING_KIND,
                                 PROMPT_FIELD, NULL, 7, 7, width - 14 - paste_space,
                                 field_height, field_tags);
    if (paste_enabled)
        prompt_gadget(&dialog, BUTTON_KIND, PROMPT_PASTE, "Paste",
                      width - 65, 7, 58, line_height, NULL);
    prompt_gadget(&dialog, BUTTON_KIND, PROMPT_ACCEPT, accept,
                  7, buttons_y, 58, line_height, NULL);
    prompt_gadget(&dialog, BUTTON_KIND, PROMPT_CANCEL, "Cancel",
                  width - 65, buttons_y, 58, line_height, NULL);

    if (!list_mode && count > 0) {
        prompt_gadget(&dialog, BUTTON_KIND, PROMPT_PREV, "Previous",
                      width / 2 - 69, buttons_y, 67, line_height, NULL);
        prompt_gadget(&dialog, BUTTON_KIND, PROMPT_NEXT, "Next",
                      width / 2 + 3, buttons_y, 59, line_height, NULL);
    }
    if (!dialog.last)
        goto done;

    AddGList(dialog.window, dialog.gadgets, -1, -1, NULL);
    RefreshGList(dialog.gadgets, dialog.window, NULL, -1);
    GT_RefreshWindow(dialog.window, NULL);
    if (!list_mode)
        focus_field = !ActivateGadget(dialog.field, dialog.window, NULL);

    result = -1;
    while (!finished) {
        ULONG signals = Wait((1UL << dialog.window->UserPort->mp_SigBit) | SIGBREAKF_CTRL_C);
        if (signals & SIGBREAKF_CTRL_C)
            break;

        while (!finished && (message = GT_GetIMsg(dialog.window->UserPort))) {
            ULONG event = message->Class;
            UWORD code = message->Code;
            struct Gadget *gadget = (event == IDCMP_GADGETUP) ? message->IAddress : NULL;
            UWORD id = gadget ? gadget->GadgetID : 0;

            if (event == IDCMP_REFRESHWINDOW) {
                GT_BeginRefresh(dialog.window);
                GT_EndRefresh(dialog.window, TRUE);
            } else if (event == IDCMP_ACTIVEWINDOW && focus_field) {
                /* WA_Activate can take effect after OpenWindowTags returns. */
                focus_field = !ActivateGadget(dialog.field, dialog.window, NULL);
            } else if (event == IDCMP_CLOSEWINDOW || id == PROMPT_CANCEL ||
                       (event == IDCMP_RAWKEY && code == 0x45) ||
                       (!list_mode && id == PROMPT_FIELD && code == 0x1b)) {
                finished = 1;
            } else if (id == PROMPT_PASTE) {
                paste_into_prompt(&dialog, size);
            } else if (list_mode && id == PROMPT_FIELD && code < count) {
                selected = code;
            } else if (!list_mode && (id == PROMPT_PREV || id == PROMPT_NEXT)) {
                if (id == PROMPT_PREV)
                    selected = (selected + 1) % count;
                else
                    selected = selected <= 0 ? count - 1 : selected - 1;
                GT_SetGadgetAttrs(dialog.field, dialog.window, NULL,
                                  GTST_String, items[selected], TAG_DONE);
                ActivateGadget(dialog.field, dialog.window, NULL);
            } else if (id == PROMPT_ACCEPT || (!list_mode && id == PROMPT_FIELD) ||
                       (event == IDCMP_RAWKEY && (code == 0x44 || code == 0x43))) {
                if (list_mode) {
                    result = selected;
                    finished = 1;
                } else {
                    STRPTR value = NULL;

                    /* Read the current field while the accept event is live. */
                    if (GT_GetGadgetAttrs(dialog.field, dialog.window, NULL,
                                         GTST_String, &value, TAG_DONE) == 1 && value) {
                        size_t length = min(strlen(value), (size_t)size - 1);

                        memmove(buffer, value, length);
                        buffer[length] = '\0';
                        result = 0;
                        finished = 1;
                    } else {
                        DisplayBeep(display.screen);
                    }
                }
            }
            GT_ReplyIMsg(message);
        }
    }

done:
    if (dialog.window)
        CloseWindow(dialog.window);
    if (dialog.gadgets)
        FreeGadgets(dialog.gadgets);
    free(nodes);
    ActivateWindow(display.window);
    return result;
}

int NativePrompt(const char *title, const char *accept, char *buffer, int size,
                 const char *const *history, int count, int paste_enabled)
{
    int selected = -1;
    int i;

    for (i = 0; i < count; ++i) {
        if (!strcmp(buffer, history[i])) {
            selected = i;
            break;
        }
    }
    return run_prompt(title, accept, buffer, size, history, count, selected, paste_enabled) >= 0;
}

/* Copy names under Intuition's lock and open screens only after unlocking. */
static char (*public_screens(int *count))[PUBLIC_NAME_SIZE]
{
    struct List *list;
    struct PubScreenNode *node;
    char (*names)[PUBLIC_NAME_SIZE];
    int capacity = 1;
    int i = 1;

    list = LockPubScreenList();
    for (node = (struct PubScreenNode *)list->lh_Head; node->psn_Node.ln_Succ;
         node = (struct PubScreenNode *)node->psn_Node.ln_Succ)
        ++capacity;
    UnlockPubScreenList();

    names = calloc(capacity, sizeof(*names));
    if (!names)
        return NULL;
    strcpy(names[0], "Workbench");

    list = LockPubScreenList();
    for (node = (struct PubScreenNode *)list->lh_Head;
         node->psn_Node.ln_Succ && i < capacity;
         node = (struct PubScreenNode *)node->psn_Node.ln_Succ) {
        const char *name = node->psn_Node.ln_Name;
        if (!(node->psn_Flags & PSNF_PRIVATE) && name && *name &&
            stricmp(name, "Workbench") && strlen(name) < PUBLIC_NAME_SIZE)
            strcpy(names[i++], name);
    }
    UnlockPubScreenList();

    *count = i;
    return names;
}

static int switch_public(const char *name)
{
    if (!stricmp(name, "Workbench")) {
        int result = NativeSwitchDisplay(NATIVE_WORKBENCH, NULL);
        if (result >= 0)
            strcpy(public_name, "Workbench");
        return result;
    }
    return NativeSwitchDisplay(NATIVE_PUBLIC_SCREEN, name);
}

int NativeSelectPublic(enum NativeAction action)
{
    int count, i, choice, result = 0, selected = -1;
    char (*names)[PUBLIC_NAME_SIZE];
    const char *target = display.type == NATIVE_WORKBENCH ? "Workbench" :
                         display.type == NATIVE_PUBLIC_SCREEN ? public_name : NULL;

    if (action == NATIVE_PUBLIC_SCREEN && *public_name) {
        result = switch_public(public_name);
        if (result >= 0)
            return result;
    }

    names = public_screens(&count);
    if (!names)
        return -1;

    if (action == NATIVE_PREV_PUBLIC || action == NATIVE_NEXT_PUBLIC) {
        int next = action == NATIVE_NEXT_PUBLIC ? 1 : -1;
        for (i = 0; target && i < count; ++i) {
            if (!stricmp(names[i], target)) {
                selected = i;
                break;
            }
        }
        choice = selected < 0 ? (next > 0 ? 0 : count - 1) :
                               (selected + count + next) % count;
        if (choice != selected) {
            /* Visiting Workbench in the rotation retains the last named screen. */
            result = choice ? switch_public(names[choice]) :
                              NativeSwitchDisplay(NATIVE_WORKBENCH, NULL);
        }
    } else {
        const char **labels = calloc(count, sizeof(*labels));
        if (!labels) {
            free(names);
            return -1;
        }
        for (i = 0; i < count; ++i) {
            labels[i] = names[i];
            if (*public_name && !stricmp(public_name, names[i]))
                selected = i;
        }
        choice = run_prompt(ALYNX_DISPLAY_NAME " - Choose Public Screen", "Open", NULL, 0,
                            labels, count, selected < 0 ? 0 : selected, 0);
        if (choice >= 0)
            result = switch_public(names[choice]);
        else
            result = choice == -1 ? 0 : -1;
        free(labels);
    }
    free(names);
    return result;
}

static int title_room(const struct NativeDisplay *view)
{
    const struct Screen *screen = view->screen;
    const struct Window *window = view->window;
    const int own = view->type == NATIVE_OWN_SCREEN;
    const int width = own ? screen->Width : window->Width;
    const int height = own ? screen->BarHeight + 1 : window->BorderTop;
    const struct Gadget *gadget = own ? screen->FirstGadget : window->FirstGadget;
    int left = own ? screen->BarHBorder : window->BorderLeft;
    int right = width - (own ? screen->BarHBorder : window->BorderRight);

    for (; gadget; gadget = gadget->NextGadget) {
        int type = gadget->GadgetType & GTYP_SYSTYPEMASK;
        int x = gadget->LeftEdge;

        if (!(gadget->GadgetType & GTYP_SYSGADGET) ||
            type == GTYP_WDRAGGING || type == GTYP_SDRAGGING ||
            (gadget->Flags & (GFLG_RELWIDTH | GFLG_RELBOTTOM)) ||
            gadget->TopEdge >= height || gadget->TopEdge + gadget->Height <= 0)
            continue;
        if (gadget->Flags & GFLG_RELRIGHT)
            x += width;
        if (x >= width / 2)
            right = min(right, x);
        else
            left = max(left, x + gadget->Width);
    }
    return max(0, right - left - 6);  /* Leave room for Intuition's title inset. */
}

static int fit_title_text(struct RastPort *port, char *text, int room)
{
    struct TextExtent extent;
    size_t length = strlen(text);
    int width = TextLength(port, text, length);
    int dots;

    if (width <= room)
        return width;
    dots = TextLength(port, "...", 3);
    if (room > dots) {
        length = TextFit(port, text, length, &extent, NULL, 1, room - dots, port->TxHeight);
        if (length) {
            length = min(length, TITLE_PART_SIZE - 4);
            strcpy(text + length, "...");
            return TextLength(port, text, length + 3);
        }
    }
    *text = '\0';
    return 0;
}

static void align_title(const struct NativeDisplay *view, char *left,
                        const char *heading, char *title)
{
    struct RastPort port;
    char right[TITLE_PART_SIZE];
    int room, left_width, right_width, space, length, gap;

    strcpy(title, left);
    if (!heading || !*heading || !view->draw_info->dri_Font)
        return;
    InitRastPort(&port);
    SetFont(&port, view->draw_info->dri_Font);
    room = title_room(view);
    /* Reserve space for Intuition's right-side window gadgets. */
    if (view->type != NATIVE_OWN_SCREEN)
        room -= TextLength(&port, "  ", 2);
    left_width = TextLength(&port, left, strlen(left));
    if (left_width > room) {
        if (fit_title_text(&port, left, room))
            strcpy(title, left);
        return;
    }
    space = TextLength(&port, " ", 1);
    if (space <= 0 || room - left_width < 3 * space)
        return;
    length = min(strcspn(heading, "\r\n"), sizeof(right) - 1);
    while (length > 0 && heading[length - 1] == ' ')
        --length;
    memcpy(right, heading, length);
    right[length] = '\0';
    right_width = fit_title_text(&port, right, room - left_width - 2 * space);
    if (right_width <= 0)
        return;
    gap = (room - left_width - right_width) / space;
    length = strlen(left);
    gap = min(gap, (int)sizeof(browser_title) - length - (int)strlen(right) - 1);
    memset(title + length, ' ', gap);
    strcpy(title + length + gap, right);
}

void NativeSetAddress(const char *address, HTParentAnchor *anchor)
{
    const char *prefix = ALYNX_DISPLAY_NAME;
    const char *name = address;
    const char *heading, *guide, *node;
    int length;
    char left[TITLE_PART_SIZE];
    char title[sizeof(browser_title)];

    if (!NativeConsoleActive())
        return;
    update_forward(&display);
#ifdef ALYNX_293
    heading = NativeDocumentTitle(anchor, &guide, &node);
#else
    heading = HTAnchor_title(anchor);
    guide = anchor ? anchor->guide_title : NULL;
    node = anchor ? anchor->guide_node_title : NULL;
#endif
    if (!name || !*name) {
        strcpy(left, prefix);
    } else if (guide) {
        snprintf(left, sizeof(left), "%s - %s", prefix, guide);
        heading = node;
    } else if (!strnicmp(name, "file://localhost/", 17)) {
        const char *end = name + strcspn(name, "#?");
        const char *p;
        for (p = name + 17; p < end; ++p)
            if (*p == '/' || *p == ':')
                name = p + 1;
        length = end - name;
        snprintf(left, sizeof(left), "%s - %.*s", prefix, length, name);
    } else {
        const char *scheme = strstr(name, "://");
        const char *authority = scheme ? scheme + 3 : NULL;
        const char *at = authority ? memchr(authority, '@', strcspn(authority, "/?#")) : NULL;
        if (at)
            snprintf(left, sizeof(left), "%s - %.*s%s",
                     prefix, (int)(authority - name), name, at + 1);
        else
            snprintf(left, sizeof(left), "%s - %s", prefix, name);
    }
    align_title(&display, left, heading, title);
    if (strcmp(title, browser_title)) {
        strcpy(browser_title, title);
        if (display.type == NATIVE_OWN_SCREEN)
            SetWindowTitles(display.window, (UBYTE *)-1, browser_title);
        else
            SetWindowTitles(display.window, browser_title, (UBYTE *)-1);
    }
}

static void mark_cells(int row, int col, int length, UBYTE set, UBYTE clear)
{
    struct lnel *line;
    int end, i;

    if (!NativeConsoleActive() || !stdscr || row < 0 || row >= LINES ||
        col < 0 || col >= COLS || length <= 0)
        return;
    line = &stdscr->LnArry[row];
    end = col + min(COLS - col, length);
    for (i = col; i < end; ++i)
        line->ATTRS[i] = (line->ATTRS[i] & ~clear) | set;
    line->StartCol = min(line->StartCol, col);
    line->EndCol = max(line->EndCol, end - 1);
    line->Touched = TRUE;
}

void NativeMarkLink(int row, int col, int length, int selected)
{
#ifdef ALYNX_DOC_STYLES
    mark_cells(row, col, length, A_LINK | (selected == NATIVE_HOVER ?
               A_UNDERLINE : selected ? A_STANDOUT : 0), 0xff);
#else
    mark_cells(row, col, length, A_LINK | (selected ? A_STANDOUT : 0),
               selected ? 0 : A_STANDOUT);
#endif
}

#ifdef ALYNX_DOC_STYLES
/* A_EDIT and A_LINK cannot coincide in ordinary Lynx output. Reserve
 * their combination for form cells and blocking questions. */
void NativeMarkField(int row, int col, int length, int active)
{
    mark_cells(row, col, length, A_EDIT | A_LINK | (active ? A_STANDOUT : 0), 0xff);
}

int NativeEditingForm(void)
{
    return form_input;
}

int NativeTakeFieldOffset(int col)
{
    int offset = clicked_col - col;
    clicked_col = -1;
    return offset;
}

static int status_row = -1, prompt_signalled;

/* Scoped to a single browser input wait. The link array can be replaced
 * by the next navigation, scroll or reflow. Never retain URL pointers. */
static struct {
    int allowed, selected, link, row, col, dirty;
    int status, width;
    char text[MAXCOLS];
    UBYTE attrs[MAXCOLS];
} hover = {0, -1, -1, -1, -1, 0, -1, 0};

static void clear_hover(void)
{
    if (hover.link >= 0 && hover.link != hover.selected)
        NativeStyleLink(hover.link, FALSE);
    hover.link = -1;
    if (stdscr && hover.status >= 0 && hover.status < LINES && hover.width == COLS) {
        struct lnel *line = &stdscr->LnArry[hover.status];
        memcpy(line->Line, hover.text, COLS);
        memcpy(line->ATTRS, hover.attrs, COLS);
        mark_cells(hover.status, 0, COLS, 0, 0);
    }
    hover.status = -1;
}

static void suspend_hover(void)
{
    clear_hover();
    hover.allowed = hover.dirty = 0;
    hover.row = hover.col = -1;
}

void NativePanelReady(int selected)
{
    hover.selected = selected;
    hover.allowed = 1;
}

/* Preview in the existing status row. Keep the Lynx cursor, original
 * attributes and warning history untouched. Suppress URL userinfo. */
static void preview_url(const char *url)
{
    struct lnel *line;
    const char *host, *end, *after = NULL;
    int i;

    if (status_row < 0 || status_row >= LINES || COLS > MAXCOLS || COLS < 4)
        return;
    line = &stdscr->LnArry[status_row];
    hover.status = status_row;
    hover.width = COLS;
    memcpy(hover.text, line->Line, COLS);
    memcpy(hover.attrs, line->ATTRS, COLS);
    host = url + strcspn(url, ":/?#");
    if (!strncmp(host, "://", 3)) {
        const char *p;
        host += 3;
        end = host + strcspn(host, "/?#");
        for (p = host; p < end; ++p)
            if (*p == '@')
                after = p + 1;
    }
    memset(line->Line, ' ', COLS);
    for (i = 0; i < COLS && *url; ++i) {
        unsigned char ch;
        if (url == host && after)
            url = after;
        if (!*url)
            break;
        ch = *url++;
        line->Line[i] = ch < 32 || (ch >= 127 && ch < 160) ? '?' : ch;
    }
    if (*url)
        memcpy(line->Line + COLS - 3, "...", 3);
    mark_cells(status_row, 0, COLS, A_STANDOUT, 0xff);
}

/* Collapse queued pixel motion into one lookup for the final cell. */
static void hover_position(int x, int y)
{
    int row = -1, col = -1;

    if (!browser_input || !hover.allowed || form_input || pending_refit ||
        status_editing || display.own_scroll_grab || display.own_arrow)
        return;
    if (x >= TextOriginX && y >= TextOriginY &&
        x < TextOriginX + COLS * FontWidth && y < TextOriginY + LINES * FontHeight) {
        row = (y - TextOriginY) / FontHeight;
        col = (x - TextOriginX) / FontWidth;
    }
    if (row != hover.row || col != hover.col) {
        hover.row = row;
        hover.col = col;
        hover.dirty = 1;
    }
}

static void update_hover(void)
{
    const char *url;
    int next;

    if (!hover.dirty)
        return;
    hover.dirty = 0;
    next = LYLinkAt(hover.row, hover.col);
    url = NativeHoverURL(next);
    if (!url || !*url)
        next = -1;
    if (next == hover.link)
        return;
    clear_hover();
    hover.link = next;
    if (next >= 0) {
        if (next != hover.selected)
            NativeStyleLink(next, NATIVE_HOVER);
        preview_url(url);
    }
    wrefresh(stdscr);
}

int NativeStatusRow(void)
{
    return status_row;
}

void NativeStatusAt(int row)
{
    suspend_hover();
    status_row = row;
    prompt_signalled = 0;
}

void NativeQuestion(int waiting)
{
    static UBYTE saved[MAXCOLS];
    static int width, row;
    if (!NativeConsoleActive() || !stdscr)
        return;
    if (waiting) {
        suspend_hover();
        row = status_row;
        width = 0;
        if (row < 0 || row >= LINES || COLS > MAXCOLS)
            return;
        width = COLS;
        memcpy(saved, stdscr->LnArry[row].ATTRS, width);
        mark_cells(row, 0, width, A_EDIT | A_LINK | A_BOLD, 0xff);
        wrefresh(stdscr);
        if (!prompt_signalled && beep_on_prompt)
            DisplayBeep(display.screen);
        prompt_signalled = 1;
    } else if (width && row == status_row && row < LINES && width == COLS) {
        memcpy(stdscr->LnArry[row].ATTRS, saved, width);
        mark_cells(row, 0, width, 0, 0);
        wrefresh(stdscr);
        width = 0;
    }
}
#endif

void NativeEditStatus(int row, int editing)
{
#ifdef ALYNX_DOC_STYLES
    if (editing)
        suspend_hover();
#endif
    status_editing = editing;
    mark_cells(row, 0, COLS, editing ? A_EDIT : 0, editing ? 0 : A_EDIT);
}

int NativeStatusEditing(void)
{
    return status_editing;
}

int NativeRefit(void)
{
    struct NativeGadgets *replacement = NULL;
    int cols, rows, result;

    pending_refit = 0;
    if (!read_grid(&display, &cols, &rows))
        return -1;
    if (display.chrome_width != display.window->Width ||
        display.chrome_height != display.window->Height) {
        replacement = create_gadgets(&display);
        if (!replacement)
            return -1;
    }

    result = ResizeCursesGrid(cols, rows);
    if (result < 0) {
        free_gadget_lists(replacement);
        return result;
    }
    display.display_cols = cols;
    display.display_rows = rows;
    if (replacement) {
        struct NativeGadgets *old = display.gadgets;

        if (display.type == NATIVE_OWN_SCREEN)
            RemoveGList(display.window, &old->back_edge, 1);
        RemoveGList(display.window, old->head, -1);
        old->next = display.retired_gadgets;
        display.retired_gadgets = old;
        display.gadgets = replacement;
        display.scroller_dragging = 0;
        display.scroller_top = -1;
        stop_own_scroll();
        LCursorLine = LCursorCol = -1;
        draw_chrome(&display);
    }
    /* Smart Refresh can preserve a strip next to the moved prop gadget.
     * The client repaint stops at BorderRight. Let Intuition restore the
     * frame even when coalesced size events leave the grid unchanged. */
    if (display.scrollbar) {
        RefreshWindowFrame(display.window);
        RefreshGList(display.scrollbar, display.window, NULL, 3);
    }
    return result;
}

int NativeChooseScreenMode(void)
{
    struct ScreenModeRequester *requester;
    struct Hook mode_filter = {.h_Entry = (HOOKFUNC)filter_screen_mode};
    ULONG mode = configured_own_mode();
    BOOL accepted;
    int result = 0;

    if (only_8bit_modes && screen_mode_depth(mode) > MAX_INDEXED_DEPTH)
        mode = INVALID_ID;
    if (!AslBase)
        AslBase = OpenLibrary("asl.library", 39);
    if (!AslBase)
        return -1;
    requester = AllocAslRequest(ASL_ScreenModeRequest, NULL);
    if (!requester)
        return -1;
    accepted = AslRequestTags(requester, ASLSM_Window, display.window, ASLSM_SleepWindow, TRUE,
        ASLSM_TitleText, ALYNX_DISPLAY_NAME " - Own Screen Mode",
        ASLSM_PositiveText, "Open Screen",
        mode == INVALID_ID ? TAG_IGNORE : ASLSM_InitialDisplayID, mode,
        ASLSM_MinWidth, 320, ASLSM_MinHeight, 100,
        ASLSM_MaxDepth, only_8bit_modes ? MAX_INDEXED_DEPTH : 32,
        only_8bit_modes ? ASLSM_FilterFunc : TAG_IGNORE, &mode_filter,
        ASLSM_DoWidth, FALSE, ASLSM_DoHeight, FALSE, ASLSM_DoDepth, FALSE,
        TAG_DONE);
    if (accepted)
        mode = requester->sm_DisplayID;
    FreeAslRequest(requester);
    if (!accepted)
        return 0;
    if (mode == INVALID_ID || ModeNotAvailable(mode))
        return -1;
    if (display.type != NATIVE_OWN_SCREEN ||
        mode != GetVPModeID(&display.screen->ViewPort))
        result = switch_display(NATIVE_OWN_SCREEN, mode, NULL);
    if (result < 0)
        return result;
    own_mode = mode;
    clone_workbench_mode = FALSE;
    update_checks(&display);
    return result;
}

static int request_file_path(const char *initial_drawer, const char *filename,
                             char *path, int size, BOOL save)
{
    struct FileRequester *requester;
    char *remembered_drawer = save ? download_drawer : open_drawer;
    const char *drawer = *remembered_drawer ? remembered_drawer : initial_drawer;
    int result = 0;

    if (!AslBase)
        AslBase = OpenLibrary("asl.library", 39);
    if (!AslBase)
        return -1;
    requester = AllocAslRequest(ASL_FileRequest, NULL);
    if (!requester)
        return -1;
    if (AslRequestTags(requester, ASLFR_Window, display.window, ASLFR_SleepWindow, TRUE,
        ASLFR_TitleText, save ? "Save anywhere on disk" : "Open File",
        ASLFR_PositiveText, save ? "Save" : "Open",
        ASLFR_InitialDrawer, drawer, ASLFR_InitialFile, filename,
        ASLFR_DoSaveMode, save, TAG_DONE) && requester->fr_Drawer &&
        requester->fr_File && *requester->fr_File) {
        size_t length = strlen(requester->fr_Drawer);
        result = -1;
        if (length < (size_t)size && length < DRAWER_SIZE) {
            strcpy(path, requester->fr_Drawer);
            if (AddPart(path, requester->fr_File, size)) {
                strcpy(remembered_drawer, requester->fr_Drawer);
                result = 1;
            }
        }
    }
    FreeAslRequest(requester);
    return result;
}

int NativeOpenPath(char *path, int size)
{
    char current_drawer[DRAWER_SIZE] = "";

    if (!*open_drawer) {
        BPTR lock = Lock("", ACCESS_READ);

        if (lock) {
            if (!NameFromLock(lock, current_drawer, sizeof(current_drawer)))
                *current_drawer = '\0';
            UnLock(lock);
        }
    }
    return request_file_path(current_drawer, "", path, size, FALSE);
}

int NativeDownloadPath(const char *initial_drawer, const char *filename,
                       char *path, int size)
{
    return request_file_path(initial_drawer, filename, path, size, TRUE);
}

int NativeSaveSettings(void)
{
    char prefs[PUBLIC_NAME_SIZE + 32];
    char warning_delay[16];
    const char *engine = LYWebSearchName(LYWebSearchCurrent());
    int length = sprintf(prefs, "%u %08lx %s", (unsigned)display.type,
                         own_mode, public_name);

    if (!save_window_box() ||
        !SetVar(PREFS_NAME, prefs, length, GVF_GLOBAL_ONLY | GVF_SAVE_VAR))
        return 0;
#ifdef ALYNX_DOC_STYLES
    if (!SetVar(COLOUR_PREFS_NAME, scheme_names[scheme], strlen(scheme_names[scheme]),
                GVF_GLOBAL_ONLY | GVF_SAVE_VAR))
        return 0;
#endif
    if (!SetVar(CLONE_WORKBENCH_PREFS_NAME, clone_workbench_mode ? "1" : "0", 1,
                GVF_GLOBAL_ONLY | GVF_SAVE_VAR))
        return 0;
#ifdef ALYNX_DOC_STYLES
    if (!SetVar(BEEP_PREFS_NAME, beep_on_prompt ? "1" : "0", 1,
                GVF_GLOBAL_ONLY | GVF_SAVE_VAR))
        return 0;
#endif
    if (!SetVar(MODE_FILTER_PREFS_NAME, only_8bit_modes ? "1" : "0", 1,
                GVF_GLOBAL_ONLY | GVF_SAVE_VAR))
        return 0;
    if (engine && !SetVar(SEARCH_PREFS_NAME, engine, strlen(engine),
                          GVF_GLOBAL_ONLY | GVF_SAVE_VAR))
        return 0;
    if (*open_drawer &&
        !SetVar(OPEN_PREFS_NAME, open_drawer, strlen(open_drawer),
                GVF_GLOBAL_ONLY | GVF_SAVE_VAR))
        return 0;
    if (*download_drawer &&
        !SetVar(DOWNLOAD_PREFS_NAME, download_drawer, strlen(download_drawer),
                GVF_GLOBAL_ONLY | GVF_SAVE_VAR))
        return 0;
    length = snprintf(warning_delay, sizeof(warning_delay), "%d", LYWarningDelayMs);
    return SetVar(LY_WARNING_DELAY_PREFS, warning_delay, length,
                  GVF_GLOBAL_ONLY | GVF_SAVE_VAR) != 0;
}

static int requester(const char *title, const char *format, const char *buttons,
                     CONST_APTR args)
{
    struct EasyStruct request;

    request.es_StructSize = sizeof(request);
    request.es_Flags = 0;
    request.es_Title = title;
    request.es_TextFormat = format;
    request.es_GadgetFormat = buttons;
    return EasyRequestArgs(display.window, &request, NULL, args);
}

#ifdef ALYNX_DOC_STYLES
static void apply_colour_scheme(void)
{
    configure_colours(&display, FALSE);
    install_display();
    SetBPen(RPort, NativeBackgroundPen);
    clearok(stdscr, TRUE);
    wrefresh(stdscr);
    if (display.type == NATIVE_OWN_SCREEN) {
        RefreshGList(display.gadgets->head, display.window, NULL, -1);
        draw_own_scrollbar(&display, TRUE);
    }
}
#endif

/* The URI address is already separated from the subject and other fields. */
static char *decode_mail_address(const char *address, size_t length)
{
    char *text;
    size_t i;

    if (!length)
        return NULL;
    for (i = 0; i < length; ++i) {
        if (address[i] == '%') {
            if (length - i < 3 || !isxdigit((unsigned char)address[i + 1]) ||
                !isxdigit((unsigned char)address[i + 2]) ||
                (address[i + 1] == '0' && address[i + 2] == '0'))
                return NULL;
            i += 2;
        }
    }

    text = malloc(length + 1);
    if (!text)
        return NULL;
    memcpy(text, address, length);
    text[length] = '\0';
    HTUnEscape(text);
    for (i = 0; text[i]; ++i) {
        if ((unsigned char)text[i] < ' ' || text[i] == 127) {
            free(text);
            return NULL;
        }
    }
    return text;
}

void NativeMailAddress(const char *preview, const char *address, size_t length)
{
    char *text = decode_mail_address(address, length);
    ULONG args[] = { (ULONG)preview };
    const char *format = *preview ? "Open this address in your mail program:\n\n%s"
                                   : "This mail link has no recipient.";

    if (requester(ALYNX_DISPLAY_NAME " - Mail Link", format,
                  text ? "Copy Address|OK" : "OK", args) == 1 &&
        text && !NativeCopyText(text))
        requester(ALYNX_DISPLAY_NAME, "Could not copy the address.", "OK", NULL);
    free(text);
}

void NativeWarningDelay(void)
{
    char title[40], value[16];

    snprintf(title, sizeof(title), "Warning Delay (0-%d ms)", LY_WARNING_DELAY_MAX_MS);
    snprintf(value, sizeof(value), "%d", LYWarningDelayMs);
    while (NativePrompt(title, "OK", value, sizeof(value), NULL, 0, 0)) {
        if (LYSetWarningDelay(value))
            return;
        requester(ALYNX_DISPLAY_NAME, "Enter a whole number in the range shown.", "OK", NULL);
    }
}

void NativeSearchHelp(void)
{
    requester(ALYNX_DISPLAY_NAME " - Search Engines",
        "Edit lynx.cfg (or the -cfg file).\n"
        "Add a line per search engine.\n\n"
        "GET:  SEARCH:Name|URL\n"
        "POST: SEARCH:Name|URL|q={query}\n"
        "Put {query} in the URL or POST body.\n\n"
        "Restart ALynx to load the list.\n"
        "Save Settings remembers the choice.",
        "OK", NULL);
}

void NativeAbout(void)
{
    requester("About " ALYNX_DISPLAY_NAME,
#ifdef ALYNX_68K_RELEASE
        ALYNX_RELEASE ALYNX_SUFFIX " (" ALYNX_AMIGA_DATE ")\n"
#else
        ALYNX_DISPLAY_NAME " (" ALYNX_AMIGA_DATE ")\n"
#endif
        "Back to the roots. Back on the web.\n\n"
#ifdef ALYNX_293
#ifdef __mc68060__
        "Native build for AmigaOS 3.0 (68060)\n"
#elif defined(__mc68020__) && !defined(__PPC__)
        "Native build for AmigaOS 3.0 (68020+)\n"
#else
        "Native build for AmigaOS 3.0 (68000+)\n"
#endif
        "Intuition UI, bsdsocket.library, HTTPS via AmiSSL (020+)\n\n"
#else
        "Intuition UI, bsdsocket.library, HTTPS via AmiSSL\n"
        "Native build for AmigaOS 3.0 (68020+)\n\n"
#endif
        "Revived and updated by Leif Oppermann.\n"
        "ALynx build: " ALYNX_BUILD_COMMIT "\n\n"
#ifdef ALYNX_293
        "Browser core: Lynx 2.9.3 (26.05.2026)\n"
        "by Thomas E. Dickey and the lynx-dev community.\n\n"
#else
        /* Release date from Lynx 2.5 CHANGES. */
        "Integrated HTML and character tables\n"
        "from Lynx 2.5 (02.05.1996).\n\n"
#endif
        /* Port date from src_alynx/src/version.h. */
        "Based on " ALYNX_LEGACY_PORT " (03.02.1996), Peter Marquardt's\n"
        /* FM snapshot date from src_alynx/distr/ALynx/CHANGES. */
        "Amiga port of " ALYNX_LYNX_BASE " (30.01.1996), developed\n"
        "by Foteos Macrides and Lynx contributors.\n\n"
        "Original Lynx by Lou Montulli, Michael Grobe\n"
        "and Charles Rezac at the University of Kansas",
        "OK", NULL);
}

void NativeBrowserInput(int enabled)
{
    browser_input = enabled;
#ifdef ALYNX_DOC_STYLES
    if (NativeConsoleActive()) {
        ReportMouse(enabled || display.own_scroll_grab, display.window);
        if (!enabled)
            suspend_hover();
        else if (display.window->Flags & WFLG_WINDOWACTIVE)
            hover_position(display.window->MouseX, display.window->MouseY);
    }
#endif
    if (!enabled) {
        pressed_link = -1;
        if (display.own_arrow)
            stop_own_scroll();
    }
}

void NativeFormInput(int editing)
{
#ifdef ALYNX_DOC_STYLES
    if (editing)
        suspend_hover();
#endif
    form_input = editing;
}

int NativeShiftKey(UWORD code, UWORD qualifier)
{
    if ((code < 0x4c || code > 0x4f) ||
        !(qualifier & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) ||
        (qualifier & (IEQUALIFIER_CONTROL | IEQUALIFIER_LALT | IEQUALIFIER_RALT |
                      IEQUALIFIER_LCOMMAND | IEQUALIFIER_RCOMMAND)))
        return 0;
    if (code == 0x4c || code == 0x4d)
        return browser_input ? (code == 0x4c ? KEY_PPAGE : KEY_NPAGE) : 0;
    if (browser_input && !form_input) {
        if (!(qualifier & IEQUALIFIER_REPEAT))
            pending_action = code == 0x4f ? NATIVE_PREV_PUBLIC : NATIVE_NEXT_PUBLIC;
        return KEY_NATIVE_ACTION;
    }

    /* Lynx's edit map already uses Ctrl+A/E for beginning/end of input. */
    return code == 0x4f ? 1 : 5;
}

int NativeHasAction(void)
{
    if (NativeAppIconPoll()) {
        ScreenToFront(CursesScreen);
        WindowToFront(CursesWindow);
        ActivateWindow(CursesWindow);
    }
    if (browser_input && pending_action == NATIVE_NONE && !pending_refit &&
        NativeDropPending())
        pending_action = NATIVE_DROP_FILE;
    return browser_input && (pending_action != NATIVE_NONE || pending_refit);
}

enum NativeAction NativeTakeAction(void)
{
    enum NativeAction action = pending_action;

    pending_action = NATIVE_NONE;
    return action != NATIVE_NONE ? action : pending_refit ? NATIVE_REFIT : NATIVE_NONE;
}

int NativeTakeClickedLink(void)
{
    int link = clicked_link;

    clicked_link = -1;
    return link;
}

struct IntuiMessage *NativeGetMessage(void)
{
    struct IntuiMessage *message = GT_GetIMsg(CursesWindow->UserPort);

#ifdef ALYNX_DOC_STYLES
    if (!message)
        update_hover();
#endif
    /* GadTools can still decode queued events from a detached list. */
    if (!message && display.retired_gadgets) {
        free_gadget_lists(display.retired_gadgets);
        display.retired_gadgets = NULL;
    }
    return message;
}

void NativeReplyMessage(struct IntuiMessage *message)
{
    GT_ReplyIMsg(message);
}

static int link_at_mouse(const struct IntuiMessage *message)
{
    int x = message->MouseX - TextOriginX;
    int y = message->MouseY - TextOriginY;

    if (!browser_input || pending_refit || x < 0 || y < 0)
        return -1;
    return LYLinkAt(y / FontHeight, x / FontWidth);
}

static void queue_scroll(int top, int dragging)
{
    display.scroller_dragging = dragging;
    display.scroll_top = min(max(0, top), display.scroll_total - display.scroll_visible);
    pending_action = NATIVE_SCROLL;
}

static void move_own_scroll_drag(int mouse_y, int dragging)
{
    struct OwnScrollBox box = own_scroll_box(&display);
    int travel = box.track - box.thumb;
    int thumb = min(max(0, mouse_y - display.own_scroll_grab + 1), travel);
    int top = thumb == box.top ? display.scroll_top :
              scale_scroll(thumb, travel, display.scroll_total - display.scroll_visible);

    if (!dragging)
        stop_own_scroll();
    if (browser_input && !pending_refit && (top != display.scroll_top || !dragging))
        queue_scroll(top, dragging);
}

static int own_scroll_button(const struct IntuiMessage *message)
{
    struct OwnScrollBox box;
    int y = message->MouseY;

    if (message->Code == SELECTUP && display.own_arrow) {
        int direction = display.own_arrow;
        box = own_scroll_box(&display);
        stop_own_scroll();
        if (browser_input && !pending_refit &&
            own_arrow_at(&box, message->MouseX, y) == direction)
            queue_scroll(display.scroll_top + direction, FALSE);
        return 1;
    }
    if (message->Code == SELECTUP && display.own_scroll_grab) {
        move_own_scroll_drag(y, FALSE);
        return 1;
    }
    if (message->Code != SELECTDOWN || !browser_input || pending_refit)
        return 0;
    box = own_scroll_box(&display);
    if (message->MouseX < box.left ||
        message->MouseX >= display.window->Width || y < 0 || y >= box.end)
        return 0;

    pressed_link = -1;
    if (display.scroll_visible >= display.scroll_total)
        return 1;
    if (y >= box.track && y < box.arrows_top)
        return 1;
    if (y >= box.arrows_top) {
        display.own_arrow = own_arrow_at(&box, message->MouseX, y);
        display.own_arrow_inside = 1;
        ReportMouse(TRUE, display.window);
        draw_own_arrow(&display, &box, display.own_arrow);
    } else if (y >= box.top && y < box.top + box.thumb) {
        display.own_scroll_grab = y - box.top + 1;
        ReportMouse(TRUE, display.window);
    } else {
        int page = max(1, display.scroll_visible - 1);

        queue_scroll(display.scroll_top + (y < box.top ? -page : page), FALSE);
    }
    return 1;
}

static void scroll_step(int up)
{
    if (browser_input && !pending_refit && NativeScrollActive()) {
        int top = display.scroll_top;
        int below = display.scroll_total - display.scroll_visible - top;
        int next = up ? top - min(WHEEL_SCROLL_LINES, top)
                      : top + min(WHEEL_SCROLL_LINES, below);

        if (next != top)
            queue_scroll(next, FALSE);
    }
}

int NativeWheelKey(UWORD code)
{
    UWORD key = code & ~IECODE_UP_PREFIX;

    if (key != NEWMOUSE_WHEEL_UP && key != NEWMOUSE_WHEEL_DOWN)
        return 0;
    if (!(code & IECODE_UP_PREFIX))
        scroll_step(key == NEWMOUSE_WHEEL_UP);
    return 1;
}

int NativeNumpadKey(UWORD code, UWORD qualifier)
{
    if (!browser_input || form_input ||
        (qualifier & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT |
                      IEQUALIFIER_CONTROL | IEQUALIFIER_LALT | IEQUALIFIER_RALT |
                      IEQUALIFIER_LCOMMAND | IEQUALIFIER_RCOMMAND)))
        return 0;

    /* Physical keypad raw keydown codes, before keymap translation. */
    switch (code) {
    case 0x1d: return KEY_END;    /* 1 */
    case 0x1e:                    /* 2 */
    case 0x3e:                    /* 8 */
        scroll_step(code == 0x3e);
        return KEY_NATIVE_ACTION;
    case 0x1f: return KEY_NPAGE;  /* 3 */
    case 0x2d: return KEY_LEFT;   /* 4 */
    case 0x2f: return KEY_RIGHT;  /* 6 */
    case 0x3d: return KEY_HOME;   /* 7 */
    case 0x3f: return KEY_PPAGE;  /* 9 */
    default:   return 0;
    }
}

static void scroller_moved(int top, int dragging)
{
    if (browser_input) {
        int range = display.scroller_total - display.scroller_visible;

        display.scroller_top = top;
        queue_scroll(scale_scroll(min(max(0, top), range), range,
                                  display.scroll_total - display.scroll_visible), dragging);
    } else {
        /* Resync when the browser takes input back from a prompt. */
        display.scroller_top = -1;
    }
}

void NativeProcessMessage(struct IntuiMessage *message)
{
    struct MenuItem *item;
    int i;

    switch (message->Class) {
    case IDCMP_IDCMPUPDATE:
        if (display.scrollbar && message->IAddress &&
            GetTagData(GA_ID, 0, message->IAddress) == NATIVE_SCROLL) {
            ULONG top = GetTagData(PGA_Top, ~0UL, message->IAddress);

            if (top != ~0UL)
                scroller_moved(top, (message->Qualifier & IEQUALIFIER_LEFTBUTTON) != 0);
        }
        break;
    case IDCMP_MOUSEBUTTONS:
        if (display.type == NATIVE_OWN_SCREEN && own_scroll_button(message))
            break;
        if (message->Code == SELECTDOWN) {
            pressed_link = link_at_mouse(message);
        } else if (message->Code == SELECTUP) {
            if (pressed_link >= 0 && pressed_link == link_at_mouse(message)) {
                clicked_link = pressed_link;
#ifdef ALYNX_DOC_STYLES
                clicked_col = (message->MouseX - TextOriginX) / FontWidth;
#endif
                pending_action = NATIVE_ACTIVATE_LINK;
            }
            pressed_link = -1;
        }
        break;
    case IDCMP_MOUSEMOVE:
        if (display.own_arrow) {
            struct OwnScrollBox box = own_scroll_box(&display);
            int inside = own_arrow_at(&box, message->MouseX, message->MouseY) == display.own_arrow;
            if (!(message->Qualifier & IEQUALIFIER_LEFTBUTTON))
                stop_own_scroll();
            else if (inside != display.own_arrow_inside) {
                display.own_arrow_inside = inside;
                draw_own_arrow(&display, &box, display.own_arrow);
            }
        } else if (display.own_scroll_grab)
            move_own_scroll_drag(message->MouseY,
                (message->Qualifier & IEQUALIFIER_LEFTBUTTON) != 0);
#ifdef ALYNX_DOC_STYLES
        else
            hover_position(message->MouseX, message->MouseY);
        break;
    case IDCMP_ACTIVEWINDOW:
        hover_position(message->MouseX, message->MouseY);
#endif
        break;
    case IDCMP_INACTIVEWINDOW:
#ifdef ALYNX_DOC_STYLES
        hover_position(-1, -1);
        pressed_link = -1;
#endif
        stop_own_scroll();
        break;
    case IDCMP_NEWSIZE:
        stop_own_scroll();
        pending_refit = 1;
        break;
    case IDCMP_REFRESHWINDOW:
        GT_BeginRefresh(CursesWindow);
        if (stdscr && !pending_refit) {
            clearok(stdscr, TRUE);
            wrefresh(stdscr);
            if (display.type == NATIVE_OWN_SCREEN)
                draw_own_scrollbar(&display, TRUE);
        }
        GT_EndRefresh(CursesWindow, TRUE);
        break;
    case IDCMP_MENUPICK:
        stop_own_scroll();
        item = ItemAddress(display.menu, message->Code);
        if (item && GTMENUITEM_USERDATA(item)) {
            ULONG action = (ULONG)GTMENUITEM_USERDATA(item);
            if (action >= NATIVE_SEARCH_ENGINE_FIRST)
                LYWebSearchSelect(action - NATIVE_SEARCH_ENGINE_FIRST);
#ifdef ALYNX_DOC_STYLES
            else if (action == NATIVE_BEEP)
                beep_on_prompt = (item->Flags & CHECKED) != 0;
            else if (action >= NATIVE_SCHEME_FIRST && action <= NATIVE_SCHEME_LAST) {
                scheme = (enum ColourScheme)(action - NATIVE_SCHEME_FIRST);
                apply_colour_scheme();
            }
#endif
            else if (action == NATIVE_RESET_WINDOW && browser_input)
                reset_window();
            else if (action == NATIVE_MODE_FILTER)
                only_8bit_modes = (item->Flags & CHECKED) != 0;
            else if (action == NATIVE_CLONE_WORKBENCH)
                clone_workbench_mode = (item->Flags & CHECKED) != 0;
            else if (browser_input)
                pending_action = (enum NativeAction)action;
        }
        update_checks(&display);
        break;
    case IDCMP_CLOSEWINDOW:
        pending_action = NATIVE_QUIT;
        break;
    case IDCMP_GADGETUP:
        if (browser_input && display.type == NATIVE_OWN_SCREEN &&
            message->IAddress == &display.gadgets->back_edge) {
            pressed_link = -1;
            pending_action = NATIVE_BACK;
            break;
        }
        if (browser_input && display.scrollbar) {
            if (message->IAddress == display.scrollbar) {
                if (display.scroller_dragging && display.scroller_top >= 0)
                    scroller_moved(display.scroller_top, FALSE);
                break;
            }
            if (message->IAddress == display.scroll_arrows[0]) {
                queue_scroll(display.scroll_top - 1, FALSE);
                break;
            }
            if (message->IAddress == display.scroll_arrows[1]) {
                queue_scroll(display.scroll_top + 1, FALSE);
                break;
            }
        }
        for (i = 0; browser_input && i < BUTTON_COUNT; ++i) {
            if (message->IAddress == display.gadgets->buttons[i]) {
                pending_action = button_ids[i];
                break;
            }
        }
        break;
    }
}
