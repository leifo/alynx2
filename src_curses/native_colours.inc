/* Included by native_ui.c. Never reprogram a shared screen. */
#define COLOUR_PREFS_NAME "ALynxColourScheme"
static const char *const scheme_names[COLOUR_SCHEME_COUNT] = {"Workbench", "Dark ANSI", "ALynx"};

/* MagicWB 2.1p ClickForColors with ALynx dark red in the spare relief
 * slot. Keep the system roles in pens 0-3 for four-colour screens. */
enum ALynxPen {
    ALYNX_GREY, ALYNX_BLACK, ALYNX_WHITE, ALYNX_BLUE,
    ALYNX_RED, ALYNX_PALE, ALYNX_BEIGE, ALYNX_SALMON
};
static const ULONG alynx_rgb[8] = {
    0x959595, 0x000000, 0xffffff, 0x3b67a2,
    0x660000, 0xafafaf, 0xaa907c, 0xffa997
};
/* ASL can draw drawers with pen 2 (AROS) or the highlight pen (3).
 * Keep both readable on black and reserve 6/7 for dark surfaces. */
enum DarkPen {
    DARK_BLACK, DARK_WHITE, DARK_TEAL, DARK_STEEL,
    DARK_CYAN, DARK_AMBER, DARK_SLATE, DARK_UMBER
};
static const ULONG dark_rgb[8] = {
    0x000000, 0xffffff, 0x559999, 0x557799,
    0x00bbff, 0xddaa55, 0x394554, 0x44332e
};

static void read_scheme(void)
{
    char name[24];
    unsigned i;
    int n = GetVar(COLOUR_PREFS_NAME, name, sizeof(name), GVF_GLOBAL_ONLY);
    scheme = SCHEME_ALYNX;
    if (n <= 0 || n >= (int)sizeof(name))
        return;
    name[n] = 0;
    /* Old MagicWB preferences select the new default. Save as ALynx. */
    if (!stricmp(name, "MagicWB"))
        return;
    if (!stricmp(name, "NComm ANSI")) {
        scheme = SCHEME_DARK_ANSI;
        return;
    }
    for (i = 0; i < COLOUR_SCHEME_COUNT; ++i)
        if (!stricmp(name, scheme_names[i]))
            scheme = (enum ColourScheme)i;
}

static ULONG component(ULONG rgb, int channel)
{
    return ((rgb >> (16 - 8 * channel)) & 255) * 0x01010101UL;
}

/* Save ALynx's initial colours per screen so changes can be applied
 * in place, even when there is too little Chip RAM for a second screen. */
static void own_palette(struct NativeDisplay *view, int opening)
{
    ULONG table[1 + 8 * 3 + 1];
    struct ViewPort *vp = &view->screen->ViewPort;
    int count = view->draw_info->dri_Depth >= 3 ? 8 : 4;
    int i;
    const ULONG *rgb = NULL;

    if (view->type != NATIVE_OWN_SCREEN || view->draw_info->dri_Depth < 2)
        return;
    if (opening)
        GetRGB32(vp->ColorMap, 0, count, view->initial_rgb);
    table[0] = (ULONG)count << 16;
    memcpy(table + 1, view->initial_rgb, count * 3 * sizeof(ULONG));
    if (scheme == SCHEME_ALYNX)
        rgb = alynx_rgb;
    else if (scheme == SCHEME_DARK_ANSI)
        rgb = dark_rgb;
    if (rgb) {
        for (i = 0; i < 3 * count; ++i)
            table[1+i] = component(rgb[i/3], i%3);
    } else if (scheme == SCHEME_WORKBENCH) {
        struct Screen *wb = LockPubScreen("Workbench");
        if (wb) {
            struct DrawInfo *info = GetScreenDrawInfo(wb);
            if (info) {
                static const UWORD roles[] = {
                    BACKGROUNDPEN, TEXTPEN, SHINEPEN, FILLPEN,
                    FILLTEXTPEN, SHADOWPEN, HIGHLIGHTTEXTPEN, BARDETAILPEN
                };
                for (i = 0; i < count; ++i)
                    GetRGB32(wb->ViewPort.ColorMap, info->dri_Pens[roles[i]],
                             1, table + 1 + 3*i);
                FreeScreenDrawInfo(wb, info);
            }
            UnlockPubScreen(NULL, wb);
        }
    }
    table[1 + count * 3] = 0;
    LoadRGB32(vp, table);
}

/* FindColor only reads the map. Reject distant matches on e.g. four-colour
 * public screens. Use the system pen when a highlight would hide its text. */
static UWORD theme_pen(struct NativeDisplay *view, unsigned index,
                       UWORD against, int contrast, UWORD fallback)
{
    ULONG rgb, actual[3];
    struct ColorMap *map = view->screen->ViewPort.ColorMap;
    LONG pen;
    int i;

    if (view->type == NATIVE_OWN_SCREEN) {
        if (index >= 4 && view->draw_info->dri_Depth < 3)
            return fallback;
        pen = index;
    } else {
        rgb = scheme == SCHEME_DARK_ANSI ? dark_rgb[index] : alynx_rgb[index];
        pen = FindColor(map, component(rgb, 0), component(rgb, 1),
                        component(rgb, 2), -1);
        if (pen < 0 || pen >= map->Count)
            return fallback;
        GetRGB32(map, pen, 1, actual);
        for (i = 0; i < 3; ++i)
            if (abs((int)(actual[i] >> 24) - (int)(component(rgb,i) >> 24)) > 48)
                return fallback;
    }
    return pen_contrast(view, pen, against) >= contrast ? (UWORD)pen : fallback;
}

static void configure_colours(struct NativeDisplay *view, int opening)
{
    struct DrawInfo *info = view->draw_info;
    struct DocumentPens *doc = &view->doc;
    UWORD fg, bg, shine = info->dri_Pens[SHINEPEN];

    own_palette(view, opening);
    view->text_pen = fg = info->dri_Pens[TEXTPEN];
    view->background_pen = bg = info->dri_Pens[BACKGROUNDPEN];
    view->select_pen = info->dri_Pens[FILLPEN];
    view->select_text_pen = info->dri_Pens[FILLTEXTPEN];
    choose_text_pens(view, info);

    doc->heading = doc->code = doc->emphasis = fg;
    doc->pre_bg = doc->quote_bg = doc->inline_bg = bg;
    /* Start with system colours that work even on shallow screens. */
    doc->match_fg = bg;
    doc->match_bg = fg;
    if (shine != view->select_pen && pen_contrast(view, shine, bg) >= 25 &&
        pen_contrast(view, shine, fg) >= 65) {
        doc->match_fg = fg;
        doc->match_bg = shine;
    }
    doc->field_fg = fg;
    doc->field_bg = doc->match_fg == fg ? shine : bg;
    doc->focus_fg = bg;
    doc->focus_bg = fg;
    if (scheme == SCHEME_ALYNX) {
        UWORD salmon;
        UWORD blue = theme_pen(view, ALYNX_BLUE, bg, 25, view->link_pen);
        UWORD white = theme_pen(view, ALYNX_WHITE, blue, 55, fg);
        doc->heading = theme_pen(view, ALYNX_RED, bg, 38, fg);
        if (blue != fg && pen_contrast(view, blue, white) >= 55) {
            view->link_pen = view->select_pen = blue;
            view->select_text_pen = white;
        }
        view->edit_pen = theme_pen(view, ALYNX_WHITE, fg, 65, view->edit_pen);
        if (pen_contrast(view, view->edit_pen, fg) >= 65)
            view->edit_text_pen = fg;
        doc->inline_bg = doc->pre_bg = theme_pen(view, ALYNX_PALE, fg, 60, bg);
        if (doc->inline_bg != bg && doc->inline_bg != shine &&
            pen_contrast(view, shine, fg) >= 65) {
            doc->field_bg = doc->inline_bg;
            doc->focus_bg = shine;
            doc->focus_fg = fg;
        }
        doc->quote_bg = theme_pen(view, ALYNX_BEIGE, fg, 55, bg);
        salmon = theme_pen(view, ALYNX_SALMON, fg, 65, bg);
        if (salmon != bg) {
            doc->match_fg = fg;
            doc->match_bg = salmon;
        }
    } else if (scheme == SCHEME_DARK_ANSI) {
        view->link_pen = theme_pen(view, DARK_CYAN, bg, 45,
            view->type == NATIVE_OWN_SCREEN ? DARK_STEEL : view->link_pen);
        doc->heading = theme_pen(view, DARK_TEAL, bg, 45, fg);
        if (view->type == NATIVE_OWN_SCREEN) {
            UWORD slate = theme_pen(view, DARK_SLATE, fg, 65, DARK_STEEL);
            view->select_pen = theme_pen(view, DARK_AMBER, bg, 55, fg);
            view->select_text_pen = bg;
            view->edit_pen = slate;
            view->edit_text_pen = fg;
            doc->inline_bg = doc->pre_bg = slate;
            doc->quote_bg = theme_pen(view, DARK_UMBER, fg, 65, slate);
            doc->match_bg = theme_pen(view, DARK_TEAL, bg, 55, DARK_STEEL);
            doc->match_fg = bg;
            doc->field_bg = slate;
            doc->focus_bg = view->select_pen;
        }
    } else if (view->type == NATIVE_OWN_SCREEN && info->dri_Depth >= 3 &&
               pen_contrast(view, 4, view->select_pen) >= 35) {
        view->select_text_pen = 4;
    }
    /* Prefer link ink on the shine pen. On dark screens invert the
       ordinary link colours instead. Never allocate or change host pens. */
    doc->hover_fg = view->link_pen;
    doc->hover_bg = shine;
    if (scheme == SCHEME_DARK_ANSI || shine == view->select_pen ||
        pen_contrast(view, shine, bg) < 25 ||
        pen_contrast(view, view->link_pen, shine) < 50) {
        doc->hover_fg = bg;
        doc->hover_bg = view->link_pen;
        if (doc->hover_bg == view->select_pen ||
            pen_contrast(view, doc->hover_fg, doc->hover_bg) < 45)
            doc->hover_bg = fg;
    }
    doc->prompt_bg = doc->match_bg;
    doc->prompt_fg = doc->match_fg;
    doc->info_fg = view->select_text_pen;
    doc->info_bg = view->select_pen;
    view->own_scroll_pen = view->select_pen != bg ? view->select_pen : fg;
    if (scheme == SCHEME_DARK_ANSI && view->type == NATIVE_OWN_SCREEN) {
        doc->info_bg = doc->field_bg;
        doc->info_fg = fg;
        doc->prompt_bg = view->select_pen;
        view->own_scroll_pen = DARK_STEEL;
    }
}
