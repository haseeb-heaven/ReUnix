/* ReUnix project code; not part of original Research Unix V7.
 *
 * Microwindows session entry point.  Starts the V7 framebuffer/input
 * host and runs a small Nano-X desktop on the built-in server.
 */

#include <nano-X.h>

#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_v7host.h"

#define DESKTOP_WIDTH 640
#define DESKTOP_HEIGHT 480
#define EVENT_TIMEOUT_MS 30

static int log_fd = -1;
static GR_GC_ID gc;
static GR_WINDOW_ID desktop_window;
static GR_WINDOW_ID panel_window;
static GR_WINDOW_ID box_window;
static int box_x = 120;
static int box_y = 120;

void mw_debug_log(const char *text)
{
    if (log_fd >= 0 && text != NULL)
        (void)v7_write(log_fd, text, strlen(text));
}

static void log_number(const char *label, int value)
{
    char text[64];
    int len = snprintf(text, sizeof(text), "%s %d\n", label, value);

    if (len > 0)
        mw_debug_log(text);
}

static void draw_box(void)
{
    GrSetGCForeground(gc, GR_RGB(51, 102, 204));
    GrFillRect(box_window, gc, 0, 0, 96, 72);
    GrSetGCForeground(gc, GR_RGB(240, 240, 240));
    GrRect(box_window, gc, 0, 0, 95, 71);
    GrFlush();
}

static void redraw_desktop(void)
{
    GrSetGCForeground(gc, GR_RGB(96, 112, 128));
    GrFillRect(desktop_window, gc, 0, 0, DESKTOP_WIDTH, DESKTOP_HEIGHT);
    GrSetGCForeground(gc, GR_RGB(32, 40, 52));
    GrFillRect(panel_window, gc, 0, 0, DESKTOP_WIDTH, 36);
    GrFlush();
}

static void handle_event(const GR_EVENT *event)
{
    switch (event->type) {
    case GR_EVENT_TYPE_EXPOSURE:
        redraw_desktop();
        draw_box();
        break;
    case GR_EVENT_TYPE_MOUSE_MOTION:
        box_x = event->mouse.x - 48;
        box_y = event->mouse.y - 36;
        if (box_x < 0)
            box_x = 0;
        if (box_y < 36)
            box_y = 36;
        GrMoveWindow(box_window, box_x, box_y);
        break;
    case GR_EVENT_TYPE_KEY_DOWN:
        log_number("session: key", (int)event->keystroke.ch);
        break;
    case GR_EVENT_TYPE_CLOSE_REQ:
        mw_debug_log("session: close requested\n");
        break;
    default:
        break;
    }
}

int main(int argc, char **argv)
{
    GR_EVENT event;

    (void)argc;
    (void)argv;

    log_fd = v7_creat("/tmp/mw.log", 0644);
    mw_debug_log("session: start\n");
    if (!mw_v7host_start()) {
        mw_debug_log("session: host start failed\n");
        return 1;
    }
    mw_debug_log("session: host ready\n");

    if (GrOpen() < 0) {
        mw_debug_log("session: GrOpen failed\n");
        return 1;
    }
    mw_debug_log("session: GrOpen ok\n");

    gc = GrNewGC();
    if (gc == 0) {
        mw_debug_log("session: GrNewGC failed\n");
        return 1;
    }
    desktop_window = GrNewWindow(GR_ROOT_WINDOW_ID, 0, 0, DESKTOP_WIDTH, DESKTOP_HEIGHT, 0,
                                 GR_RGB(96, 112, 128), 0);
    panel_window = GrNewWindow(desktop_window, 0, DESKTOP_HEIGHT - 36, DESKTOP_WIDTH, 36, 0,
                               GR_RGB(32, 40, 52), 0);
    box_window = GrNewWindow(desktop_window, box_x, box_y, 96, 72, 0,
                             GR_RGB(51, 102, 204), 0);
    GrSelectEvents(desktop_window,
                   GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_MOUSE_MOTION |
                       GR_EVENT_MASK_KEY_DOWN | GR_EVENT_MASK_CLOSE_REQ);
    GrMapWindow(desktop_window);
    GrMapWindow(panel_window);
    GrMapWindow(box_window);
    mw_debug_log("session: windows mapped\n");

    for (;;) {
        mw_v7host_poll_input();
        GrGetNextEventTimeout(&event, EVENT_TIMEOUT_MS);
        handle_event(&event);
    }
}
