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
#define PANEL_HEIGHT 36
#define EVENT_TIMEOUT_MS 30

static int log_fd = -1;
static GR_GC_ID gc;
static GR_FONT_ID font;
static GR_WINDOW_ID desktop_window;
static GR_WINDOW_ID panel_window;
static GR_WINDOW_ID terminal_window;
static GR_WINDOW_ID files_window;
static GR_WINDOW_ID tool_window;
static int tool_x = 400;
static int tool_y = 300;
static int drag_offset_x;
static int drag_offset_y;
static bool dragging;
static long last_clock_second = -1;

void mw_debug_log(const char *text)
{
    if (log_fd >= 0 && text != NULL)
        (void)v7_write(log_fd, text, strlen(text));
}

static void draw_text(GR_WINDOW_ID window, int x, int y, const char *text)
{
    GrText(window, gc, x, y, (void *)text, (int)strlen(text), GR_TFTOP);
}

static void draw_panel(void)
{
    char clock[16];
    long now = (long)v7_time(NULL);
    int hour = (int)((now / 3600) % 24);
    int minute = (int)((now / 60) % 60);
    int second = (int)(now % 60);

    (void)snprintf(clock, sizeof(clock), "%02d:%02d:%02d", hour, minute, second);
    GrSetGCForeground(gc, GR_RGB(32, 40, 52));
    GrFillRect(panel_window, gc, 0, 0, DESKTOP_WIDTH, PANEL_HEIGHT);
    GrSetGCForeground(gc, GR_RGB(220, 226, 235));
    draw_text(panel_window, 10, 12, "ReUnix");
    draw_text(panel_window, DESKTOP_WIDTH - 80, 12, clock);
    last_clock_second = now;
}

static void draw_terminal(void)
{
    GrSetGCForeground(gc, GR_RGB(8, 12, 10));
    GrFillRect(terminal_window, gc, 0, 0, 300, 160);
    GrSetGCForeground(gc, GR_RGB(80, 220, 120));
    draw_text(terminal_window, 8, 8, "ReUnix terminal");
    draw_text(terminal_window, 8, 26, "$ uname -a");
    draw_text(terminal_window, 8, 44, "ReUnix IA-32");
    draw_text(terminal_window, 8, 62, "$ ls /bin");
    draw_text(terminal_window, 8, 80, "sh  ls  cat  mwsession");
    GrSetGCForeground(gc, GR_RGB(80, 220, 120));
    draw_text(terminal_window, 8, 116, "$ _");
}

static void draw_files(void)
{
    static const char *const rows[] = {"bin", "dev", "etc", "usr", "tmp"};
    int index;

    GrSetGCForeground(gc, GR_RGB(236, 238, 242));
    GrFillRect(files_window, gc, 0, 0, 220, 140);
    GrSetGCForeground(gc, GR_RGB(30, 36, 48));
    draw_text(files_window, 8, 8, "/");
    GrSetGCForeground(gc, GR_RGB(51, 102, 204));
    for (index = 0; index < 5; index++) {
        GrFillRect(files_window, gc, 8, 28 + index * 20, 14, 12);
        GrSetGCForeground(gc, GR_RGB(30, 36, 48));
        draw_text(files_window, 30, 28 + index * 20, rows[index]);
        GrSetGCForeground(gc, GR_RGB(51, 102, 204));
    }
}

static void draw_tool(void)
{
    GrSetGCForeground(gc, GR_RGB(51, 102, 204));
    GrFillRect(tool_window, gc, 0, 0, 140, 80);
    GrSetGCForeground(gc, GR_RGB(240, 244, 250));
    GrRect(tool_window, gc, 0, 0, 139, 79);
    draw_text(tool_window, 10, 12, "Drag me");
}

static void redraw_all(void)
{
    GrSetGCForeground(gc, GR_RGB(96, 112, 128));
    GrFillRect(desktop_window, gc, 0, 0, DESKTOP_WIDTH, DESKTOP_HEIGHT);
    draw_terminal();
    draw_files();
    draw_tool();
    draw_panel();
    GrFlush();
}

static void handle_event(const GR_EVENT *event)
{
    switch (event->type) {
    case GR_EVENT_TYPE_EXPOSURE:
        if (event->exposure.wid == desktop_window)
            redraw_all();
        else if (event->exposure.wid == terminal_window)
            draw_terminal();
        else if (event->exposure.wid == files_window)
            draw_files();
        else if (event->exposure.wid == tool_window)
            draw_tool();
        else
            draw_panel();
        GrFlush();
        break;
    case GR_EVENT_TYPE_MOUSE_MOTION:
        if (dragging) {
            tool_x = event->mouse.x - drag_offset_x;
            tool_y = event->mouse.y - drag_offset_y;
            if (tool_x < 0)
                tool_x = 0;
            if (tool_y < PANEL_HEIGHT)
                tool_y = PANEL_HEIGHT;
            GrMoveWindow(tool_window, tool_x, tool_y);
        }
        break;
    case GR_EVENT_TYPE_BUTTON_DOWN:
        if (event->button.buttons & MWBUTTON_L) {
            dragging = true;
            drag_offset_x = event->button.x - tool_x;
            drag_offset_y = event->button.y - tool_y;
        }
        break;
    case GR_EVENT_TYPE_BUTTON_UP:
        dragging = false;
        break;
    case GR_EVENT_TYPE_KEY_DOWN:
        mw_debug_log("session: key\n");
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
    font = GrCreateFontEx(GR_FONT_SYSTEM_FIXED, 0, 0, NULL);
    if (font != 0)
        GrSetGCFont(gc, font);

    desktop_window = GrNewWindow(GR_ROOT_WINDOW_ID, 0, 0, DESKTOP_WIDTH, DESKTOP_HEIGHT, 0,
                                 GR_RGB(96, 112, 128), 0);
    panel_window = GrNewWindow(desktop_window, 0, DESKTOP_HEIGHT - PANEL_HEIGHT, DESKTOP_WIDTH,
                               PANEL_HEIGHT, 0, GR_RGB(32, 40, 52), 0);
    terminal_window = GrNewWindow(desktop_window, 36, 44, 300, 160, 1,
                                  GR_RGB(8, 12, 10), GR_RGB(160, 170, 180));
    files_window = GrNewWindow(desktop_window, 372, 72, 220, 140, 1,
                               GR_RGB(236, 238, 242), GR_RGB(160, 170, 180));
    tool_window = GrNewWindow(desktop_window, tool_x, tool_y, 140, 80, 1,
                              GR_RGB(51, 102, 204), GR_RGB(240, 244, 250));
    GrSelectEvents(desktop_window,
                   GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_MOUSE_MOTION |
                       GR_EVENT_MASK_BUTTON_DOWN | GR_EVENT_MASK_BUTTON_UP |
                       GR_EVENT_MASK_KEY_DOWN);
    GrSelectEvents(panel_window, GR_EVENT_MASK_EXPOSURE);
    GrSelectEvents(terminal_window, GR_EVENT_MASK_EXPOSURE);
    GrSelectEvents(files_window, GR_EVENT_MASK_EXPOSURE);
    GrSelectEvents(tool_window, GR_EVENT_MASK_EXPOSURE);
    GrMapWindow(desktop_window);
    GrMapWindow(panel_window);
    GrMapWindow(terminal_window);
    GrMapWindow(files_window);
    GrMapWindow(tool_window);
    mw_debug_log("session: windows mapped\n");

    for (;;) {
        mw_v7host_poll_input();
        GrGetNextEventTimeout(&event, EVENT_TIMEOUT_MS);
        handle_event(&event);
        if ((long)v7_time(NULL) != last_clock_second)
            draw_panel();
    }
}
