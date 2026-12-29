/* One Workbench AppIcon per Intuition session, independent of the window. */
#include "native_appicon.h"
#include "alynx_version.h"
#include <stdlib.h>
#include <string.h>
#include <workbench/workbench.h>
#include <workbench/startup.h>
#include <proto/dos.h>
#include <proto/exec.h>

/* Private bases keep Workbench optional, including on a bare Shell boot. */
static struct Library *app_icon_base, *app_wb_base;
#define ICON_BASE_NAME app_icon_base
#define WB_BASE_NAME app_wb_base
#include <proto/icon.h>
#include <proto/wb.h>

static struct MsgPort *port;
static struct DiskObject *image;
static struct AppIcon *icon;

struct Drop {
    struct Drop *next;
    char path[];
};
static struct Drop *first, *last;
static int failed;

void NativeAppIconOpen(void)
{
    if (icon)
        return;

    app_wb_base = OpenLibrary("workbench.library", 37);
    app_icon_base = OpenLibrary("icon.library", 37);
    if (app_wb_base && app_icon_base &&
        (port = CreateMsgPort()) && (image = GetDefDiskObject(WBTOOL))) {
        /* AddAppIconA requires a zero type, even for a default tool image. */
        image->do_Type = 0;
        image->do_CurrentX = image->do_CurrentY = NO_ICON_POSITION;
        icon = AddAppIconA(0, 0, ALYNX_DISPLAY_NAME, port, 0, image, NULL);
    }
    if (!icon)
        NativeAppIconClose();
}

unsigned long NativeAppIconSignal(void)
{
    return port ? 1UL << port->mp_SigBit : 0;
}

/* Workbench owns both the lock and the name until ReplyMsg. Keep only
 * resolved path copies, never the message or a borrowed lock. */
static void queue_file(const struct WBArg *arg)
{
    char path[1024];
    struct Drop *item;

    if (!arg->wa_Lock || !arg->wa_Name || !*arg->wa_Name ||
        !NameFromLock(arg->wa_Lock, path, sizeof(path)) ||
        !AddPart(path, arg->wa_Name, sizeof(path))) {
        failed = 1;
        return;
    }
    item = malloc(sizeof(*item) + strlen(path) + 1);
    if (!item) {
        failed = 1;
        return;
    }
    item->next = NULL;
    strcpy(item->path, path);
    if (last)
        last->next = item;
    else
        first = item;
    last = item;
}

int NativeAppIconPoll(void)
{
    struct AppMessage *msg;
    int activate = 0;

    while (port && (msg = (struct AppMessage *)GetMsg(port))) {
        if (msg->am_Type == AMTYPE_APPICON) {
            LONG i;

            activate = 1; /* A double click has no arguments. */
            for (i = 0; msg->am_ArgList && i < msg->am_NumArgs; ++i)
                queue_file(&msg->am_ArgList[i]);
        }
        ReplyMsg((struct Message *)msg);
    }
    return activate;
}

int NativeDropPending(void)
{
    return first != NULL || failed;
}

/* Feed one file per browser iteration so each visit gets its own history. */
int NativeTakeDrop(char *path, int size)
{
    struct Drop *item = first;
    int result = -1;

    if (!item) {
        failed = 0;
        return -1;
    }
    first = item->next;
    if (!first)
        last = NULL;
    if (size > 0 && strlen(item->path) < (size_t)size) {
        strcpy(path, item->path);
        result = 1;
    }
    free(item);
    return result;
}

void NativeAppIconClose(void)
{
    struct Message *msg;

    if (icon)
        RemoveAppIcon(icon);
    icon = NULL;
    if (port) {
        while ((msg = GetMsg(port)))
            ReplyMsg(msg);
        DeleteMsgPort(port);
        port = NULL;
    }
    while (first) {
        struct Drop *item = first;
        first = item->next;
        free(item);
    }
    last = NULL;
    failed = 0;
    if (image)
        FreeDiskObject(image);
    image = NULL;
    if (app_icon_base)
        CloseLibrary(app_icon_base);
    if (app_wb_base)
        CloseLibrary(app_wb_base);
    app_icon_base = app_wb_base = NULL;
}
