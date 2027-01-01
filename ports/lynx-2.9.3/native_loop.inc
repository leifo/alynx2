/* Included by LYMainLoop.c to keep document and selection changes in the
 * main task, after Intuition has replied to the original message. */
#include <native_ui.h>
#include <native_clipboard.h>
#include <native_appicon.h>
#include <native_lynx.h>
#include <native_network.h>
#include <LYWebSearch.h>

/* NameFromLock has already resolved the DOS volume. Escape file names
 * before Lynx can treat #, percent or question marks as URL syntax. */
void NativeFileURL(char **target, const char *path)
{
    char *escaped = HTEscape(path, URL_PATH);
    LYLocalFileToURL(target, escaped);
    FREE(escaped);
}

int LYWarningDelayMs = 500;

int LYSetWarningDelay(const char *text)
{
    if (text) {
        char *end;
        long ms = strtol(text, &end, 10);
        if (end == text || *end || ms < 0 || ms > LY_WARNING_DELAY_MAX_MS)
            return 0;
        LYWarningDelayMs = (int)ms;
    }
    AlertSecs = InfoSecs = MessageSecs = LYWarningDelayMs;
    return 1;
}

int LYCanGoForward(void)
{
    return nhist_extra > 1;
}

const char *NativeDocumentTitle(HTParentAnchor *anchor, const char **guide, const char **node)
{
    *guide = anchor ? anchor->guide_title : NULL;
    *node = anchor ? anchor->guide_node_title : NULL;
    return anchor ? HTAnchor_title(anchor) : NULL;
}

/* The Amiga display charset has one byte per cell. Lynx may split a
 * single hyperlink over several lines with different starting columns. */
static int native_width(const char *text)
{
    int cells = 0;
    for (; *text; ++text)
        if (!IsSpecialAttrChar(*text))
            ++cells;
    return cells;
}

/* LYhighlight and GridText count a logical title row even when the
 * physical title has moved into the Intuition window border. */
static int native_row(int i)
{
    return links[i].ly - (no_title ? TITLE_LINES : 0);
}

int LYLinkAt(int row, int col)
{
    int i;
    if (row < 0 || row >= display_lines || col < 0 || col >= LYcols)
        return -1;
    for (i = 0; i < nlinks; ++i) {
        int piece = row - native_row(i);
        /* An empty field can have no highlight string at all. */
        if (LinkIsTextLike(i)) {
            if (!piece && col >= links[i].lx && col - links[i].lx < links[i].l_form->size)
                return i;
            continue;
        }
        if (piece >= 0) {
            const char *part = LYGetHiliteStr(i, piece);
            int x = LYGetHilitePos(i, piece);
            if (part && col >= x && col - x < native_width(part))
                return i;
        }
    }
    return -1;
}

/* Hover is a preview only. Never change curdoc.link or expose a form value. */
const char *NativeHoverURL(int i)
{
    if (i < 0 || i >= nlinks || links[i].type == WWW_FORM_LINK_TYPE)
        return NULL;
    return links[i].lname;
}

static int scroll_row = -1;

/* The page already contains the link text. Apply attributes in place,
 * including wrapped pieces, without writing into the status line. */
void NativeStyleLink(int i, int selected)
{
    int j, row;
    const char *part;

    if (i < 0 || i >= nlinks)
        return;
    row = native_row(i);

    for (j = 0; row + j < display_lines &&
                (part = LYGetHiliteStr(i, j)) != NULL; ++j)
        NativeMarkLink(row + j, LYGetHilitePos(i, j), native_width(part), selected);
}

/* Use Lynx's current file, including the last multi-bookmark selection.
 * get_bookmark_filename() would ask the user to select it all over again. */
static int bookmarks_dirty = 1;

void NativeInvalidateBookmarks(void)
{
    bookmarks_dirty = 1;
}

void NativeFreeBookmarks(struct NativeBookmarks *items)
{
    int i;
    if (items) {
        for (i = 0; i < items->count; ++i)
            FREE(items->url[i]);
        free(items);
    }
}

/* Lynx writes one <li><a href="...">title</a></li> per line. Decode
 * entities exactly once and keep percent escapes intact for Goto. */
static void native_bookmark_line(struct NativeBookmarks *items, char *line)
{
    char *href, *end, *text, *url = NULL, *title = NULL;
    char *label = items->label[items->count];
    size_t size = sizeof(items->label[0]);
    int i;

    href = LYSkipBlanks(line);
    if (!strncasecomp(href, "<li>", 4))
        href = LYSkipBlanks(href + 4);
    if (strncasecomp(href, "<a href=\"", 9))
        return;
    href += 9;
    end = strchr(href, '"');
    if (!end || end == href || end[1] != '>')
        return;
    *end = '\0';
    text = end + 2;
    end = LYstrstr(text, "</a>");
    if (!end)
        return;
    *end = '\0';
    /* In Unicode mode Lynx may precede the title with an ASCII comment. */
    if (!strncmp(text, "<!--", 4) && (end = strstr(text, "-->")) != NULL)
        text = end + 3;
    StrAllocCopy(url, href);
    LYUCTranslateHTMLString(&url, current_char_set, current_char_set, NO, NO, YES, st_URL);
    if (!non_empty(url) || strpbrk(url, "\r\n\t")) {
        FREE(url);
        return;
    }
    StrAllocCopy(title, text);
    LYUCTranslateHTMLString(&title, current_char_set, current_char_set, NO, YES, NO, st_HTML);
    text = title ? LYSkipBlanks(title) : NULL;
    if (!non_empty(text))
        text = url;
    LYStrNCpy(label, text, size - 1);
    if (strlen(text) >= size)
        strcpy(label + size - 4, "...");
    for (i = 0; label[i]; ++i)
        if ((unsigned char)label[i] < 32)
            label[i] = ' ';
    items->url[items->count++] = url;
    FREE(title);
}

static void native_bookmarks(void)
{
    static char last_page[LY_MAXPATH];
    const char *page = BookmarkPage ? BookmarkPage : "";
    struct NativeBookmarks *items = NULL;
    char path[LY_MAXPATH], *line = NULL;
    FILE *fp;
    int limit;

    if (!bookmarks_dirty && !strcmp(last_page, page))
        return;
    bookmarks_dirty = 0;
    LYStrNCpy(last_page, page, sizeof(last_page) - 1);
    limit = NativeBookmarkLimit();
    if (limit && !LYValidate && *page && NativeBookmarkPath(path, sizeof(path), page)) {
        fp = fopen(path, TXT_R);
        if (fp) {
            items = calloc(1, sizeof(*items));
            while (items && items->count < limit && LYSafeGets(&line, fp))
                native_bookmark_line(items, line);
            FREE(line);
            fclose(fp);
            if (items && !items->count)
                FREE(items);
        }
    }
    NativeSetBookmarks(items);
}

static void native_display(void)
{
    int i;
    native_bookmarks();
    NativeSetAddress(curdoc.address, HTMainAnchor);
    NativeUpdateScroll(curdoc.line - 1, HText_getNumOfLines() + 1, display_lines);
    for (i = 0; i < nlinks; ++i) {
        if (links[i].type == WWW_FORM_LINK_TYPE) {
            if (LinkIsTextLike(i))
                NativeMarkField(native_row(i), links[i].lx, links[i].l_form->size,
                                i == curdoc.link);
        } else {
            NativeStyleLink(i, i == curdoc.link);
        }
    }
    refresh();
}

static int native_nearest_link(void)
{
    int i, best = 0;
    for (i = 1; i < nlinks; ++i)
        if (abs(links[i].ly - scroll_row) < abs(links[best].ly - scroll_row))
            best = i;
    scroll_row = -1;
    return best;
}

#define LY_HOMEPAGE_SIZE 489
char NativeStartfile[2048];
int NativeImplicitHome;
static char pending_homepage[LY_HOMEPAGE_SIZE];
static int homepage_changed;

static int write_homepage(FILE *input, FILE *output, const char *url)
{
    char buffer[501];
    int start = 1, replacing = 0, found = 0;
    const char *eol = "\n";

    while (fgets(buffer, sizeof(buffer), input)) {
        char *end = strchr(buffer, '\n');

        if (end)
            eol = end > buffer && end[-1] == '\r' ? "\r\n" : "\n";
        if (start) {
            replacing = !strncasecomp(buffer, "HOMEPAGE:", 9);
            if (replacing && !found) {
                if (fprintf(output, "HOMEPAGE:%s%s", url, eol) < 0)
                    return 0;
                found = 1;
            }
        }
        if (!replacing && fputs(buffer, output) < 0)
            return 0;
        start = end != NULL;
    }
    if (ferror(input))
        return 0;
    return found || fprintf(output, "%sHOMEPAGE:%s%s", start ? "" : eol, url, eol) >= 0;
}

static int LYSaveHomepage(const char *url)
{
    const char pattern[] = "ALynx-XXXXXX";
    char *staging, *backup;
    size_t drawer_length, path_size;
    FILE *input, *output;
    int fd, ok = 0;

    if (!lynx_cfg_file || strlen(url) >= LY_HOMEPAGE_SIZE ||
        strpbrk(url, "\r\n"))
        return 0;
    input = fopen(lynx_cfg_file, "rb");
    if (!input)
        return 0;

    drawer_length = strrchr(lynx_cfg_file, '/') ? (size_t)(strrchr(lynx_cfg_file, '/') + 1 - lynx_cfg_file) : 0;
    path_size = drawer_length + sizeof(pattern);
    staging = malloc(2 * path_size);
    if (!staging) {
        fclose(input);
        return 0;
    }
    backup = staging + path_size;
    memcpy(staging, lynx_cfg_file, drawer_length);
    strcpy(staging + drawer_length, pattern);
    strcpy(backup, staging);

    fd = mkstemp(staging);
    if (fd < 0) {
        fclose(input);
        free(staging);
        return 0;
    }
    output = fdopen(fd, "wb");
    if (output) {
        ok = write_homepage(input, output, url);
        if (fclose(output) != 0)
            ok = 0;
    } else {
        close(fd);
    }
    fclose(input);

    if (ok) {
        /* AmigaDOS Rename cannot replace an existing destination. */
        ok = 0;
        fd = mkstemp(backup);
        if (fd >= 0) {
            close(fd);
            if (remove(backup) == 0 && rename(lynx_cfg_file, backup) == 0) {
                if (rename(staging, lynx_cfg_file) == 0) {
                    ok = 1;
                    remove(backup);
                } else if (rename(backup, lynx_cfg_file) != 0) {
                    fprintf(stderr, "Original configuration kept at %s\n", backup);
                }
            }
        }
    }
    if (!ok)
        remove(staging);
    free(staging);
    return ok;
}

static int prepare_homepage(char *url, size_t size)
{
    const char prefix[] = "http://";
    const char *start = url + strspn(url, " \t\r\n");
    size_t length = strlen(start);
    int type;

    while (length && isspace((unsigned char)start[length - 1]))
        --length;
    memmove(url, start, length);
    url[length] = '\0';
    if (!length)
        return TRUE;
    if (strpbrk(url, "\r\n"))
        return FALSE;

    type = is_url(url);
    if (!type && isalnum((unsigned char)url[0]) &&
        !strpbrk(url, ": \t") && length + sizeof(prefix) <= size) {
        memmove(url + sizeof(prefix) - 1, url, length + 1);
        memcpy(url, prefix, sizeof(prefix) - 1);
        type = HTTP_URL_TYPE;
    }
    return type && !(no_file_url && type == FILE_URL_TYPE);
}

/* Feed requesters into the same restricted Goto path as keyboard URLs.
 * Web search may submit a different body to an unchanged endpoint. */
static void native_visit(const char *url, const char *post, BOOLEAN *force_load)
{
    char *old = NULL;
    bstring *input = NULL;

    if (!non_empty(url) || no_goto) {
        HTInfoMsg(GOTO_DISALLOWED);
        return;
    }
    BStrCopy0(input, url);
    do_check_goto_URL(&input, &old, force_load);
    if (newdoc.address && !strcmp(newdoc.address, url) &&
        !((no_goto_http && isHTTP_URL(url)) || (no_goto_https && isHTTPS_URL(url)))) {
        LYFreePostData(&newdoc);
        if (post) {
            BStrCopy0(newdoc.post_data, post);
            StrAllocCopy(newdoc.post_content_type, "application/x-www-form-urlencoded");
        }
        newdoc.safe = FALSE;
        newdoc.isHEAD = FALSE;
        newdoc.internal_link = FALSE;
        newdoc.line = 1;
        newdoc.link = 0;
        *force_load = TRUE;
    }
    BStrFree(input);
    FREE(old);
}

static int native_action(enum NativeAction action, BOOLEAN *force_load, BOOLEAN *redraw)
{
    int result, link, dragging;
    if (action >= NATIVE_BOOKMARK_FIRST && action < NATIVE_SEARCH_ENGINE_FIRST) {
        const char *url = NativeBookmarkURL(action - NATIVE_BOOKMARK_FIRST);
        if (url && !LYValidate)
            native_visit(url, NULL, force_load);
        return LYK_DO_NOTHING;
    }
    switch (action) {
    case NATIVE_ADD_BOOKMARK: return LYK_ADD_BOOKMARK;
    case NATIVE_VIEW_BOOKMARK: return LYK_VIEW_BOOKMARK;
    case NATIVE_BACK: return LYK_PREV_DOC;
    case NATIVE_FORWARD: return LYK_NEXT_DOC;
    case NATIVE_HELP: return LYK_HELP;
    case NATIVE_QUIT: return LYK_ABORT;
    case NATIVE_RELOAD: return LYK_RELOAD;
    case NATIVE_GOTO: return LYK_GOTO;
    case NATIVE_FIND: return LYK_WHEREIS;
    case NATIVE_HOME:
        native_visit(NativeCanUseHome(homepage) ? homepage : NativeStartfile, NULL, force_load);
        return LYK_DO_NOTHING;
    case NATIVE_DROP_FILE:
    case NATIVE_OPEN_FILE: {
        char file[1024], path[LY_MAXPATH];
        char *url = NULL;
        /* Consume even a denied drop so it cannot be replayed later. */
        int dropped = action == NATIVE_DROP_FILE;
        result = dropped ? NativeTakeDrop(file, sizeof(file)) : 0;
        if (no_goto || no_file_url || no_goto_file || LYValidate) {
            HTInfoMsg("Opening local files is disallowed.");
            return LYK_DO_NOTHING;
        }
        if (!dropped)
            result = NativeOpenPath(file, sizeof(file));
        if (result > 0) {
            if (NativePath(file, path, sizeof(path))) {
                NativeFileURL(&url, path);
                native_visit(url, NULL, force_load);
                FREE(url);
            } else
                HTAlert("Cannot open this file.");
        } else if (result < 0)
            HTAlert(dropped ? "Could not open a dropped file." : "Could not select a local file.");
        return LYK_DO_NOTHING;
    }
    case NATIVE_SET_HOMEPAGE: {
        char url[LY_HOMEPAGE_SIZE];
        if (no_goto || LYValidate || no_option_save) {
            HTInfoMsg("Changing the homepage is disallowed.");
            return LYK_DO_NOTHING;
        }
        snprintf(url, sizeof(url), "%s", NonNull(homepage));
        if (NativePrompt("Set Homepage", "OK", url, sizeof(url), NULL, 0, 1)) {
            if (prepare_homepage(url, sizeof(url))) {
                strcpy(pending_homepage, url);
                homepage_changed = 1;
                StrAllocCopy(homepage, url);
                HTInfoMsg("Homepage updated. Use Save Settings to keep it.");
            } else
                HTInfoMsg("Enter a web address or leave the homepage empty.");
        }
        return LYK_DO_NOTHING;
    }
    case NATIVE_SEARCH: {
        static char query[LY_WEB_SEARCH_QUERY_SIZE];
        const char *engine = LYWebSearchName(LYWebSearchCurrent());
        char title[LY_WEB_SEARCH_NAME_SIZE + 24];
        char *url = NULL, *post = NULL;
        if (!engine) {
            NativeSearchHelp();
            return LYK_DO_NOTHING;
        }
        snprintf(title, sizeof(title), "Search %s", engine);
        if (NativePrompt(title, "Search", query, sizeof(query), NULL, 0, 0) &&
            LYWebSearchRequest(query, &url, &post)) {
            native_visit(url, post, force_load);
            FREE(url);
            FREE(post);
        }
        return LYK_DO_NOTHING;
    }
    case NATIVE_ACTIVATE_LINK:
        link = NativeTakeClickedLink();
        if (link >= 0 && link < nlinks) {
            set_curdoc_link(link);
            if (LinkIsTextLike(link)) {
#ifdef TEXTFIELDS_MAY_NEED_ACTIVATION
                textinput_activated = TRUE;
#endif
                return LYK_DO_NOTHING;
            }
            NativeTakeFieldOffset(0);
            return LYK_ACTIVATE;
        }
        return LYK_DO_NOTHING;
    case NATIVE_SCROLL:
        link = NativeScrollTop(&dragging) + 1;
        if (link != curdoc.line) {
            scroll_row = curdoc.link >= 0 && curdoc.link < nlinks ?
                         links[curdoc.link].ly : 0;
            LYSetNewline(link);
            newdoc.link = 0;
        }
        return LYK_DO_NOTHING;
    case NATIVE_COPY_DOCUMENT:
        if (non_empty(curdoc.address) && NativeCopyText(curdoc.address))
            HTInfoMsg("Document address copied.");
        else
            HTInfoMsg("Cannot copy this address.");
        return LYK_DO_NOTHING;
    case NATIVE_COPY_LINK:
        if (curdoc.link >= 0 && curdoc.link < nlinks && links[curdoc.link].lname &&
            NativeCopyText(links[curdoc.link].lname))
            HTInfoMsg("Link address copied.");
        else
            HTInfoMsg("Cannot copy this link.");
        return LYK_DO_NOTHING;
    case NATIVE_ABOUT:
        NativeAbout();
        return LYK_DO_NOTHING;
    case NATIVE_WARNING_DELAY:
        NativeWarningDelay();
        return LYK_DO_NOTHING;
    case NATIVE_SAVE:
        if (no_option_save || (homepage_changed && !LYSaveHomepage(pending_homepage))) {
            HTAlert("Cannot save the settings in lynx.cfg.");
            return LYK_DO_NOTHING;
        }
        homepage_changed = 0;
        HTInfoMsg(NativeSaveSettings() ? "Settings saved." : "Could not save settings.");
        return LYK_DO_NOTHING;
    case NATIVE_SEARCH_CONFIG:
        NativeSearchHelp();
        return LYK_DO_NOTHING;
    case NATIVE_REFIT:
        result = NativeRefit();
        break;
    case NATIVE_WORKBENCH:
    case NATIVE_OWN_SCREEN:
        result = NativeSwitchDisplay(action, NULL);
        break;
    case NATIVE_PUBLIC_SCREEN:
    case NATIVE_CHOOSE_PUBLIC:
    case NATIVE_PREV_PUBLIC:
    case NATIVE_NEXT_PUBLIC:
        result = NativeSelectPublic(action);
        break;
    case NATIVE_SCREEN_MODE:
        result = NativeChooseScreenMode();
        break;
    default:
        return LYK_DO_NOTHING;
    }
    if (result < 0)
        HTAlert("Could not open the requested display.");
    else if (result > 0) {
        recent_sizechange = TRUE;
        *redraw = TRUE;
    }
    return LYK_DO_NOTHING;
}
