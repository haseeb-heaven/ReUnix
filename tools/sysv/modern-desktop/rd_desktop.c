/* ReUnix project code; not part of original Research Unix V7 or AT&T System V sources. */
/* rd_desktop.c - modern ReUnix desktop: WM, panel, dock, launcher, wallpaper (Xlib/C11). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/extensions/shape.h>
#include "rd_ui.h"

extern int gettimeofday(struct timeval *tv, void *tz);

typedef struct {
    int icon;
    const char *title;
    const char *sub;
    const char *badge;
    int action;
} MenuDef;

static const MenuDef menu_defs[RD_NUM_ACTIONS] = {
    { ICON_FILES,    "Files",       "Browse AT&T System V files",          "MODERN",   RD_ACTION_FILES },
    { ICON_EDITOR,   "Text Editor", "Native C/Xlib editor",                "MODERN",   RD_ACTION_EDITOR },
    { ICON_TERMINAL, "Terminal",    "xterm on X11R5",                      "LEGACY",   RD_ACTION_TERM },
    { ICON_INFO,     "System Info", "OS, X server and toolkit details",    "MODERN",   RD_ACTION_INFO },
    { ICON_VI,       "AT&T vi",     "Original AT&T System V visual editor","ORIGINAL", RD_ACTION_VI },
    { ICON_TERMINAL, "AT&T ed",     "Original AT&T System V line editor",  "ORIGINAL", RD_ACTION_ED }
};

static const int desk_icon_kind[5] = { ICON_FILES, ICON_EDITOR, ICON_TERMINAL, ICON_INFO, ICON_VI };
static const char *desk_icon_label[5] = { "Files", "Editor", "Terminal", "System Info", "AT&T vi" };
static const int desk_icon_action[5] = { RD_ACTION_FILES, RD_ACTION_EDITOR, RD_ACTION_TERM, RD_ACTION_INFO, RD_ACTION_VI };
static const int dock_icon_kind[4] = { ICON_FILES, ICON_EDITOR, ICON_TERMINAL, ICON_INFO };
static const int dock_icon_action[4] = { RD_ACTION_FILES, RD_ACTION_EDITOR, RD_ACTION_TERM, RD_ACTION_INFO };

#define MENU_W 360
#define MENU_H (58 + RD_NUM_ACTIONS * 52 + 12)
#define DOCK_W 252
#define DOCK_H 62

static int ignore_xerr(Display *d, XErrorEvent *e)
{
    (void)d;
    (void)e;
    return 0;
}

long rd_now_ms(void)
{
    struct timeval tv;
    gettimeofday(&tv, 0);
    return (long)tv.tv_sec * 1000L + (long)tv.tv_usec / 1000L;
}

void rd_format_size(long sz, char *out, int outsz)
{
    if (outsz <= 0) return;
    if (sz >= 1024L * 1024L) snprintf(out, (size_t)outsz, "%ld MB", sz / (1024L * 1024L));
    else if (sz >= 1024L) snprintf(out, (size_t)outsz, "%ld KB", sz / 1024L);
    else snprintf(out, (size_t)outsz, "%ld B", sz);
}

static int find_client(const Desktop *dt, Window win)
{
    int i;
    for (i = 0; i < RD_MAX_WINS; i++) /* NOSONAR */
        if (dt->wins[i].used && dt->wins[i].client == win) return i;
    return -1;
}

static int find_frame(const Desktop *dt, Window win)
{
    int i;
    for (i = 0; i < RD_MAX_WINS; i++) /* NOSONAR */
        if (dt->wins[i].used && dt->wins[i].frame == win) return i;
    return -1;
}

static int win_alloc(const Desktop *dt)
{
    int i;
    for (i = 0; i < RD_MAX_WINS; i++) /* NOSONAR */
        if (!dt->wins[i].used) return i;
    return -1;
}

void rd_raise_overlays(Desktop *dt)
{
    Display *dpy = dt->g.dpy;
    XRaiseWindow(dpy, dt->panel_win);
    if (dt->dock_win) XRaiseWindow(dpy, dt->dock_win);
    if (dt->menu_open && dt->menu_win) XRaiseWindow(dpy, dt->menu_win);
    XFlush(dpy);
}

static void shape_round(Desktop *dt, Window win, int w, int h, int r)
{
    Display *dpy = dt->g.dpy;
    Pixmap pm;
    GC gc;
    XGCValues gv;
    int angle = 90 * 64;
    if (w < 4 || h < 4) return;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    pm = XCreatePixmap(dpy, dt->g.root, (unsigned int)w, (unsigned int)h, 1);
    gc = XCreateGC(dpy, pm, 0, &gv);
    XSetForeground(dpy, gc, 0);
    XFillRectangle(dpy, pm, gc, 0, 0, (unsigned int)w, (unsigned int)h);
    XSetForeground(dpy, gc, 1);
    XFillRectangle(dpy, pm, gc, r, 0, (unsigned int)(w - 2 * r), (unsigned int)h);
    XFillRectangle(dpy, pm, gc, 0, r, (unsigned int)w, (unsigned int)(h - 2 * r));
    XFillArc(dpy, pm, gc, 0, 0, (unsigned int)(2 * r), (unsigned int)(2 * r), 90 * 64, angle);
    XFillArc(dpy, pm, gc, w - 2 * r, 0, (unsigned int)(2 * r), (unsigned int)(2 * r), 0, angle);
    XFillArc(dpy, pm, gc, w - 2 * r, h - 2 * r, (unsigned int)(2 * r), (unsigned int)(2 * r), 270 * 64, angle);
    XFillArc(dpy, pm, gc, 0, h - 2 * r, (unsigned int)(2 * r), (unsigned int)(2 * r), 180 * 64, angle);
    XShapeCombineMask(dpy, win, ShapeBounding, 0, 0, pm, ShapeSet);
    XFreeGC(dpy, gc);
    XFreePixmap(dpy, pm);
}

static int app_icon(int app)
{
    if (app == RD_APP_FILES) return ICON_FILES;
    if (app == RD_APP_EDITOR) return ICON_EDITOR;
    if (app == RD_APP_INFO) return ICON_INFO;
    return ICON_TERMINAL;
}

static rd_color badge_color(const char *b)
{
    if (strcmp(b, "ORIGINAL") == 0) return RD_RGB(120, 72, 20);
    if (strcmp(b, "LEGACY") == 0) return RD_RGB(48, 56, 72);
    return RD_RGB(30, 64, 120);
}

static void draw_titlebar(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int active = (dt->focus == idx);
    int cx_close = w->w - 22;
    int cx_max = w->w - 46;
    int cx_min = w->w - 70;
    int cy = RD_TITLE_H / 2;
    rd_color top;
    rd_color bot;
    if (!w->used) return;
    cv_resize(&w->title_cv, w->w, RD_TITLE_H);
    top = active ? RD_RGB(43, 56, 82) : RD_RGB(32, 41, 57);
    bot = active ? RD_RGB(30, 40, 60) : RD_RGB(23, 30, 44);
    cv_round_rect_grad(&w->title_cv, 0, 0, w->w, RD_TITLE_H + 4, 10, top, bot);
    if (active) cv_fill_rect_alpha(&w->title_cv, 0, RD_TITLE_H - 2, w->w, 2, C_ACCENT, 220);
    else cv_fill_rect(&w->title_cv, 0, RD_TITLE_H - 1, w->w, 1, C_BORDER);
    cv_draw_icon(&w->title_cv, app_icon(w->app), 12, 8, 18);
    rd_text_draw(&w->title_cv, a, active ? RD_FONT_TITLE : RD_FONT_BOLD, 38, 22, w->title,
                 active ? C_TEXT : RD_RGB(190, 202, 218), 255);
    /* close button */
    cv_circle(&w->title_cv, cx_close, cy, 7, active ? C_RED : RD_RGB(130, 74, 74));
    cv_line_alpha(&w->title_cv, cx_close - 3, cy - 3, cx_close + 3, cy + 3, 2, RD_RGB(40, 20, 20), 230);
    cv_line_alpha(&w->title_cv, cx_close - 3, cy + 3, cx_close + 3, cy - 3, 2, RD_RGB(40, 20, 20), 230);
    cv_circle(&w->title_cv, cx_max, cy, 7, active ? C_GREEN : RD_RGB(74, 122, 98));
    cv_round_rect_border(&w->title_cv, cx_max - 4, cy - 4, 8, 8, 2, RD_RGB(20, 40, 30), 230, 1);
    cv_circle(&w->title_cv, cx_min, cy, 7, active ? C_YELLOW : RD_RGB(126, 106, 62));
    cv_line_alpha(&w->title_cv, cx_min - 4, cy, cx_min + 4, cy, 2, RD_RGB(40, 32, 10), 230);
    rd_present(a, w->frame, &w->title_cv);
}

void rd_draw_titlebar(Desktop *dt, int idx)
{
    draw_titlebar(dt, idx);
}

void rd_draw_panel(Desktop *dt) /* NOSONAR */
{
    RApp *a = &dt->g;
    Canvas *c = &dt->panel_cv;
    int i;
    int x;
    time_t now;
    struct tm tmv;
    const struct tm *tm;
    char tbuf[16];
    char dbuf[32];
    cv_resize(c, dt->W, RD_PANEL_H);
    cv_fill_rect_grad(c, 0, 0, dt->W, RD_PANEL_H, C_PANEL_TOP, C_PANEL_BOT);
    cv_fill_rect(c, 0, RD_PANEL_H - 1, dt->W, 1, C_BORDER);

    cv_draw_icon(c, ICON_APP, 10, 7, 24);
    rd_text_draw(c, a, RD_FONT_TITLE, 42, 25, "ReUnix", C_TEXT, 255);

    dt->menu_btn_x = 110;
    dt->menu_btn_y = 6;
    dt->menu_btn_w = 126;
    dt->menu_btn_h = 26;
    if (dt->panel_hover == -1) cv_round_rect_alpha(c, dt->menu_btn_x, dt->menu_btn_y, dt->menu_btn_w, dt->menu_btn_h, 8, C_ACCENT2, 110);
    else cv_round_rect_alpha(c, dt->menu_btn_x, dt->menu_btn_y, dt->menu_btn_w, dt->menu_btn_h, 8, C_SURFACE2, 220);
    cv_round_rect_border(c, dt->menu_btn_x, dt->menu_btn_y, dt->menu_btn_w, dt->menu_btn_h, 8, C_BORDER, 200, 1);
    cv_draw_icon(c, ICON_MENU, dt->menu_btn_x + 9, dt->menu_btn_y + 6, 14);
    rd_text_draw(c, a, RD_FONT_BOLD, dt->menu_btn_x + 30, dt->menu_btn_y + 17, "Applications", C_TEXT, 255);

    dt->task_count = 0;
    x = 250;
    for (i = 0; i < RD_MAX_WINS; i++) { /* NOSONAR */
        const Win *w = &dt->wins[i];
        int tw = 148;
        int maxx = dt->W - 190;
        int active;
        char label[24];
        if (!w->used) continue;
        if (x + tw > maxx) break;
        active = (dt->focus == i);
        if (dt->panel_hover == dt->task_count)
            cv_round_rect_alpha(c, x, 6, tw, 26, 8, C_ACCENT2, active ? 170 : 90);
        else
            cv_round_rect_alpha(c, x, 6, tw, 26, 8, active ? RD_RGB(34, 52, 86) : C_SURFACE, 255);
        cv_round_rect_border(c, x, 6, tw, 26, 8, active ? C_ACCENT : C_BORDER, 200, 1);
        cv_draw_icon(c, app_icon(w->app), x + 7, 12, 14);
        strncpy(label, w->title, 20);
        label[20] = 0;
        rd_text_draw(c, a, RD_FONT_SMALL, x + 26, 23, label, active ? C_TEXT : C_MUTED, 255);
        dt->task_x[dt->task_count] = x;
        dt->task_w[dt->task_count] = tw;
        dt->task_win[dt->task_count] = i;
        dt->task_count++;
        x += tw + 6;
    }

    now = time(0);
    localtime_r(&now, &tmv);
    tm = &tmv;
    snprintf(tbuf, sizeof(tbuf), "%02d:%02d", tm->tm_hour, tm->tm_min);
    strftime(dbuf, sizeof(dbuf), "%a %d %b", tm);
    {
        int tw = rd_text_width(a, RD_FONT_TITLE, tbuf);
        int dw = rd_text_width(a, RD_FONT_SMALL, dbuf);
        int tx = dt->W - 16 - tw;
        int dx = tx - 16 - dw;
        rd_text_draw(c, a, RD_FONT_TITLE, tx, 25, tbuf, C_TEXT, 255);
        rd_text_draw(c, a, RD_FONT_SMALL, dx, 24, dbuf, C_MUTED, 255);
        cv_circle(c, dx - 12, 19, 3, C_GREEN);
    }
    rd_present(a, dt->panel_win, c);
}

void rd_draw_dock(Desktop *dt)
{
    RApp *a = &dt->g;
    Canvas *c = &dt->dock_cv;
    int i;
    if (c->w != DOCK_W || c->h != DOCK_H) cv_resize(c, DOCK_W, DOCK_H);
    cv_round_rect_grad(c, 0, 0, DOCK_W, DOCK_H, 18, RD_RGB(26, 35, 52), RD_RGB(15, 21, 33));
    cv_round_rect_border(c, 0, 0, DOCK_W, DOCK_H, 18, C_BORDER, 230, 1);
    for (i = 0; i < 4; i++) { /* NOSONAR */
        int bx = 16 + i * 56;
        int by = 13;
        int active = 0;
        int j;
        if (dt->dock_hover == i) cv_round_rect_alpha(c, bx - 3, by - 3, 40, 40, 10, C_ACCENT2, 110);
        cv_draw_icon(c, dock_icon_kind[i], bx + 2, by + 2, 30);
        for (j = 0; j < RD_MAX_WINS; j++) { /* NOSONAR */
            const Win *w = &dt->wins[j];
            if (!w->used) continue;
            if ((i == 0 && w->app == RD_APP_FILES) || (i == 1 && w->app == RD_APP_EDITOR) ||
                (i == 2 && w->app == RD_APP_EXT) || (i == 3 && w->app == RD_APP_INFO)) active = 1;
        }
        if (active) cv_circle(c, bx + 17, DOCK_H - 5, 2, C_ACCENT);
    }
    rd_present(a, dt->dock_win, c);
}

void rd_draw_menu(Desktop *dt)
{
    RApp *a = &dt->g;
    Canvas *c = &dt->menu_cv;
    int i;
    cv_resize(c, MENU_W, MENU_H);
    cv_round_rect_grad(c, 0, 0, MENU_W, MENU_H, 14, RD_RGB(25, 34, 51), RD_RGB(14, 20, 31));
    cv_round_rect_border(c, 0, 0, MENU_W, MENU_H, 14, C_BORDER, 255, 1);
    rd_text_draw(c, a, RD_FONT_BOLD, 18, 26, "Applications", C_TEXT, 255);
    rd_text_draw(c, a, RD_FONT_SMALL, MENU_W - 18 - rd_text_width(a, RD_FONT_SMALL, "ReUnix Desktop 1.0"), 26,
                 "ReUnix Desktop 1.0", C_DIM, 255);
    cv_fill_rect(c, 14, 42, MENU_W - 28, 1, C_BORDER);
    for (i = 0; i < RD_NUM_ACTIONS; i++) { /* NOSONAR */
        int y = 54 + i * 52;
        if (dt->menu_hover == i) {
            cv_round_rect_alpha(c, 8, y, MENU_W - 16, 46, 10, C_ACCENT2, 105);
            cv_round_rect_border(c, 8, y, MENU_W - 16, 46, 10, C_ACCENT, 170, 1);
        } else {
            cv_round_rect_alpha(c, 8, y, MENU_W - 16, 46, 10, RD_RGB(28, 38, 56), 150);
        }
        cv_draw_icon(c, menu_defs[i].icon, 16, y + 8, 30);
        rd_text_draw(c, a, RD_FONT_BOLD, 58, y + 20, menu_defs[i].title, C_TEXT, 255);
        rd_text_draw(c, a, RD_FONT_SMALL, 58, y + 37, menu_defs[i].sub, C_MUTED, 255);
        {
            const char *b = menu_defs[i].badge;
            int bw = rd_text_width(a, RD_FONT_SMALL, b) + 14;
            rd_color bc = badge_color(b);
            cv_round_rect_alpha(c, MENU_W - 18 - bw, y + 14, bw, 18, 9, bc, 255);
            rd_text_draw_center(c, a, RD_FONT_SMALL, MENU_W - 18 - bw / 2, y + 27, b, C_TEXT, 255);
        }
    }
    rd_present(a, dt->menu_win, c);
}

static void show_menu(Desktop *dt)
{
    dt->menu_open = 1;
    dt->menu_hover = -1;
    XMoveWindow(dt->g.dpy, dt->menu_win, 8, RD_PANEL_H + 2);
    rd_draw_menu(dt);
    XMapRaised(dt->g.dpy, dt->menu_win);
    XFlush(dt->g.dpy);
}

static void hide_menu(Desktop *dt)
{
    if (!dt->menu_open) return;
    dt->menu_open = 0;
    XUnmapWindow(dt->g.dpy, dt->menu_win);
    XFlush(dt->g.dpy);
}

static void setup_frame(Desktop *dt, int idx, int cw, int ch, int x, int y)
{
    Win *w = &dt->wins[idx];
    Display *dpy = dt->g.dpy;
    XSetWindowAttributes swa;
    unsigned long mask;
    if (x < 0) x = 0;
    if (y < RD_PANEL_H) y = RD_PANEL_H;
    if (x + cw + 2 * RD_BORDER > dt->W) x = dt->W - cw - 2 * RD_BORDER;
    if (x < 0) x = 0;
    if (y + ch + RD_TITLE_H + RD_BORDER > dt->H) y = dt->H - ch - RD_TITLE_H - RD_BORDER;
    if (y < RD_PANEL_H) y = RD_PANEL_H;
    w->cw = cw;
    w->ch = ch;
    w->w = cw + 2 * RD_BORDER;
    w->h = ch + RD_TITLE_H + RD_BORDER;
    w->x = x;
    w->y = y;
    memset(&swa, 0, sizeof(swa));
    swa.background_pixel = C_BG_DARK;
    swa.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask |
                     SubstructureNotifyMask | EnterWindowMask | LeaveWindowMask | FocusChangeMask;
    mask = CWBackPixel | CWEventMask;
    w->frame = XCreateWindow(dpy, dt->g.root, x, y, (unsigned int)w->w, (unsigned int)w->h, 0,
                             CopyFromParent, InputOutput, CopyFromParent, mask, &swa);
    w->mapping = 1;
    XReparentWindow(dpy, w->client, w->frame, RD_BORDER, RD_TITLE_H);
    if (!w->internal) {
        XSelectInput(dpy, w->client, StructureNotifyMask | PropertyChangeMask | ButtonPressMask);
    }
    shape_round(dt, w->frame, w->w, w->h, 10);
    XMapWindow(dpy, w->frame);
    XMapWindow(dpy, w->client);
    w->mapping = 0;
    if (!w->title_cv.rgb) cv_init(&w->title_cv, w->w, RD_TITLE_H);
    draw_titlebar(dt, idx);
    rd_raise_overlays(dt);
    rd_draw_panel(dt);
    rd_draw_dock(dt);
}

static void focus_win(Desktop *dt, int idx)
{
    int old = dt->focus;
    int i;
    Display *dpy = dt->g.dpy;
    if (idx >= 0 && !dt->wins[idx].used) idx = -1;
    if (idx == old) {
        if (idx >= 0) {
            XRaiseWindow(dpy, dt->wins[idx].frame);
            rd_raise_overlays(dt);
        }
        return;
    }
    dt->focus = idx;
    if (idx >= 0) {
        Win *w = &dt->wins[idx];
        if (w->minimized) { w->minimized = 0; XMapWindow(dpy, w->frame); }
        XRaiseWindow(dpy, w->frame);
        XSetInputFocus(dpy, w->client, RevertToPointerRoot, CurrentTime);
        rd_raise_overlays(dt);
    } else {
        for (i = 0; i < RD_MAX_WINS; i++) /* NOSONAR */
            if (dt->wins[i].used && !dt->wins[i].minimized) { focus_win(dt, i); return; }
    }
    if (old >= 0 && dt->wins[old].used) draw_titlebar(dt, old);
    if (idx >= 0) draw_titlebar(dt, idx);
    rd_draw_panel(dt);
    rd_draw_dock(dt);
    XFlush(dpy);
}

static void resize_frame(Desktop *dt, int idx, int cw, int ch)
{
    Win *w = &dt->wins[idx];
    Display *dpy = dt->g.dpy;
    if (cw < 300) cw = 300;
    if (ch < 180) ch = 180;
    w->cw = cw;
    w->ch = ch;
    w->w = cw + 2 * RD_BORDER;
    w->h = ch + RD_TITLE_H + RD_BORDER;
    XMoveResizeWindow(dpy, w->frame, w->x, w->y, (unsigned int)w->w, (unsigned int)w->h);
    XMoveResizeWindow(dpy, w->client, RD_BORDER, RD_TITLE_H, (unsigned int)cw, (unsigned int)ch);
    shape_round(dt, w->frame, w->w, w->h, 10);
    draw_titlebar(dt, idx);
    if (w->internal) rd_win_redraw(dt, idx);
}

void rd_win_redraw(Desktop *dt, int idx)
{
    const Win *w = &dt->wins[idx];
    if (!w->used || !w->internal) return;
    if (w->app == RD_APP_FILES) app_files_draw(dt, idx);
    else if (w->app == RD_APP_EDITOR) app_editor_draw(dt, idx);
    else if (w->app == RD_APP_INFO) app_info_draw(dt, idx);
}

static void remove_win(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    Display *dpy = dt->g.dpy;
    int oldfocus = dt->focus;
    if (!w->used) return;
    w->used = 0;
    if (!w->internal && w->client) {
        XKillClient(dpy, w->client);
    }
    if (w->frame) {
        XDestroyWindow(dpy, w->frame);
    } else if (w->client) {
        XDestroyWindow(dpy, w->client);
    }
    w->frame = 0;
    w->client = 0;
    cv_free(&w->cv);
    cv_free(&w->title_cv);
    if (oldfocus == idx) {
        dt->focus = -1;
        focus_win(dt, -1);
    }
    rd_draw_panel(dt);
    rd_draw_dock(dt);
}

static void close_win(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    Display *dpy = dt->g.dpy;
    if (!w->used) return;
    if (!w->internal) {
        Atom prot = XInternAtom(dpy, "WM_PROTOCOLS", False);
        Atom del = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
        XEvent ev;
        memset(&ev, 0, sizeof(ev));
        ev.xclient.type = ClientMessage;
        ev.xclient.window = w->client;
        ev.xclient.message_type = prot;
        ev.xclient.format = 32;
        ev.xclient.data.l[0] = (long)del;
        ev.xclient.data.l[1] = CurrentTime;
        XSendEvent(dpy, w->client, False, NoEventMask, &ev);
        XFlush(dpy);
        return;
    }
    remove_win(dt, idx);
}

static void minimize_win(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    if (!w->used || w->minimized) return;
    w->ignore_unmap = 1;
    XUnmapWindow(dt->g.dpy, w->frame);
    w->minimized = 1;
    w->ignore_unmap = 0;
    if (dt->focus == idx) {
        dt->focus = -1;
        focus_win(dt, -1);
    }
    rd_draw_panel(dt);
    rd_draw_dock(dt);
}

static void maximize_toggle(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    if (!w->used) return;
    if (!w->maximized) {
        w->rx = w->x; w->ry = w->y; w->rw = w->cw; w->rh = w->ch;
        w->maximized = 1;
        w->x = 0;
        w->y = RD_PANEL_H;
        resize_frame(dt, idx, dt->W - 2 * RD_BORDER, dt->H - RD_PANEL_H - RD_TITLE_H - RD_BORDER);
    } else {
        w->maximized = 0;
        w->x = w->rx; w->y = w->ry;
        XMoveWindow(dt->g.dpy, w->frame, w->x, w->y);
        resize_frame(dt, idx, w->rw, w->rh);
    }
    focus_win(dt, idx);
}

static int create_internal(Desktop *dt, int app, const char *title, int cw, int ch, int x, int y)
{
    int idx = win_alloc(dt);
    Win *w;
    Display *dpy = dt->g.dpy;
    XSetWindowAttributes swa;
    unsigned long mask;
    if (idx < 0) return -1;
    w = &dt->wins[idx];
    memset(w, 0, sizeof(*w));
    w->used = 1;
    w->internal = 1;
    w->app = app;
    strncpy(w->title, title, sizeof(w->title) - 1);
    w->cw = cw;
    w->ch = ch;
    cv_init(&w->cv, cw, ch);
    memset(&swa, 0, sizeof(swa));
    swa.background_pixel = C_BG_DARK;
    swa.event_mask = ExposureMask | KeyPressMask | ButtonPressMask | ButtonReleaseMask |
                     PointerMotionMask | StructureNotifyMask;
    mask = CWBackPixel | CWEventMask;
    w->client = XCreateWindow(dpy, dt->g.root, x, y, (unsigned int)cw, (unsigned int)ch, 0,
                              CopyFromParent, InputOutput, CopyFromParent, mask, &swa);
    if (app == RD_APP_FILES) app_files_init(w);
    else if (app == RD_APP_EDITOR) app_editor_init(w);
    setup_frame(dt, idx, cw, ch, x, y);
    rd_win_redraw(dt, idx);
    focus_win(dt, idx);
    return idx;
}

static void spawn_xterm(const Desktop *dt, const char *title, const char *geom, const char *cmd, const char *arg)
{
    pid_t pid = fork();
    if (pid == 0) {
        char disp[64];
        if (DisplayString(dt->g.dpy)) {
            strncpy(disp, DisplayString(dt->g.dpy), sizeof(disp) - 1);
            disp[sizeof(disp) - 1] = 0;
            setenv("DISPLAY", disp, 1);
        }
        if (cmd) {
            execl("/usr/X/bin/xterm", "xterm", "-T", title, "-geometry", geom, "-e", cmd, arg, (char *)0);
        } else {
            execl("/usr/X/bin/xterm", "xterm", "-T", title, "-geometry", geom, (char *)0);
        }
        _exit(127);
    }
}

int rd_launch_app(Desktop *dt, int action)
{
    int i;
    int idx;
    for (i = 0; i < RD_MAX_WINS; i++) { /* NOSONAR */
        Win *w = &dt->wins[i];
        if (!w->used) continue;
        if (action == RD_ACTION_FILES && w->app == RD_APP_FILES) { focus_win(dt, i); return i; }
        if (action == RD_ACTION_EDITOR && w->app == RD_APP_EDITOR) { focus_win(dt, i); return i; }
        if (action == RD_ACTION_INFO && w->app == RD_APP_INFO) { focus_win(dt, i); return i; }
    }
    switch (action) {
    case RD_ACTION_FILES:
        idx = create_internal(dt, RD_APP_FILES, "ReUnix Files", 740, 460, 70, 76);
        return idx;
    case RD_ACTION_EDITOR:
        idx = create_internal(dt, RD_APP_EDITOR, "ReUnix Editor - notes.txt", 640, 440, 280, 150);
        return idx;
    case RD_ACTION_INFO:
        idx = create_internal(dt, RD_APP_INFO, "System Info - ReUnix Desktop", 640, 470, 600, 430);
        return idx;
    case RD_ACTION_TERM:
        spawn_xterm(dt, "Terminal - xterm (X11R5)", "86x24", 0, 0);
        return 0;
    case RD_ACTION_VI:
        spawn_xterm(dt, "vi [ORIGINAL] - AT&T System V", "90x24", "/usr/bin/vi", "/work/reunix/welcome.txt");
        return 0;
    case RD_ACTION_ED:
        spawn_xterm(dt, "ed [ORIGINAL] - AT&T System V", "90x24", "/usr/bin/ed", "/work/reunix/welcome.txt");
        return 0;
    }
    return -1;
}

static void draw_desktop(Desktop *dt) /* NOSONAR */
{
    RApp *a = &dt->g;
    Canvas *c = &dt->desktop_cv;
    int W = dt->W;
    int H = dt->H;
    int x;
    int y;
    float *blue_x;
    float *purple_x;
    float blue_y;
    float purple_y;
    cv_resize(c, W, H);
    blue_x = (float *)malloc(sizeof(float) * W);
    purple_x = (float *)malloc(sizeof(float) * W);
    if (!blue_x || !purple_x) {
        if (blue_x) free(blue_x);
        if (purple_x) free(purple_x);
        return;
    }
    for (x = 0; x < W; x++) { /* NOSONAR */
        float tx = ((float)x - 0.72f * (float)W) / (0.62f * (float)W);
        float tx2 = ((float)x - 0.20f * (float)W) / (0.55f * (float)W);
        blue_x[x] = tx * tx;
        purple_x[x] = tx2 * tx2;
    }
    for (y = 0; y < H; y++) { /* NOSONAR */
        float t = (float)y / (float)(H - 1);
        int br = (int)(10.0f + (18.0f - 10.0f) * t);
        int bg = (int)(17.0f + (14.0f - 17.0f) * t);
        int bb = (int)(32.0f + (42.0f - 32.0f) * t);
        float dy = ((float)y - 0.30f * (float)H) / (0.62f * (float)W);
        float dy2 = ((float)y - 0.78f * (float)H) / (0.55f * (float)W);
        unsigned char *row = c->rgb + (size_t)y * (size_t)W * 3;
        blue_y = dy * dy;
        purple_y = dy2 * dy2;
        for (x = 0; x < W; x++) { /* NOSONAR */
            int r = br;
            int g = bg;
            int b = bb;
            float d2 = blue_x[x] + blue_y;
            if (d2 < 1.0f) {
                float k = 1.0f - d2;
                k = k * k;
                r += (int)(18.0f * k);
                g += (int)(48.0f * k);
                b += (int)(98.0f * k);
            }
            d2 = purple_x[x] + purple_y;
            if (d2 < 1.0f) {
                float k = 1.0f - d2;
                k = k * k;
                r += (int)(62.0f * k);
                g += (int)(24.0f * k);
                b += (int)(94.0f * k);
            }
            if ((x & 47) == 0 && (y & 47) == 0) {
                r += 10; g += 12; b += 18;
            }
            if (r > 255) r = 255;
            if (g > 255) g = 255;
            if (b > 255) b = 255;
            row[x * 3] = (unsigned char)r;
            row[x * 3 + 1] = (unsigned char)g;
            row[x * 3 + 2] = (unsigned char)b;
        }
    }
    free(blue_x);
    free(purple_x);

    /* desktop icons + labels */
    for (y = 0; y < 5; y++) { /* NOSONAR */
        int ix = 44;
        int iy = 62 + y * 112;
        int cx = ix + 30;
        cv_round_rect_alpha(c, ix - 8, iy - 8, 76, 86, 14, RD_RGB(15, 23, 42), 70);
        cv_round_rect_border(c, ix - 8, iy - 8, 76, 86, 14, RD_RGB(96, 165, 250), 50, 1);
        cv_draw_icon(c, desk_icon_kind[y], ix, iy, 60);
        rd_text_draw_center(c, a, RD_FONT_UI, cx, iy + 76, desk_icon_label[y], C_TEXT, 255);
    }
    rd_text_draw(c, a, RD_FONT_SMALL, W - 26 - rd_text_width(a, RD_FONT_SMALL, "ReUnix Desktop 1.0  |  AT&T System V R4.2  |  C11 Xlib / FreeType"),
                 H - 22, "ReUnix Desktop 1.0  |  AT&T System V R4.2  |  C11 Xlib / FreeType", C_MUTED, 220);
    rd_present(a, dt->desktop_win, c);
}

static void create_windows(Desktop *dt)
{
    Display *dpy = dt->g.dpy;
    XSetWindowAttributes swa;
    unsigned long mask;

    memset(&swa, 0, sizeof(swa));
    swa.override_redirect = True;
    swa.background_pixel = C_BG_DARK;
    swa.event_mask = ExposureMask | ButtonPressMask | PointerMotionMask | LeaveWindowMask;
    mask = CWOverrideRedirect | CWBackPixel | CWEventMask;
    dt->desktop_win = XCreateWindow(dpy, dt->g.root, 0, 0, (unsigned int)dt->W, (unsigned int)dt->H, 0,
                                    CopyFromParent, InputOutput, CopyFromParent, mask, &swa);
    XMapWindow(dpy, dt->desktop_win);
    XLowerWindow(dpy, dt->desktop_win);
    cv_init(&dt->desktop_cv, dt->W, dt->H);

    swa.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | LeaveWindowMask;
    dt->panel_win = XCreateWindow(dpy, dt->g.root, 0, 0, (unsigned int)dt->W, RD_PANEL_H, 0,
                                  CopyFromParent, InputOutput, CopyFromParent, mask, &swa);
    XMapWindow(dpy, dt->panel_win);
    cv_init(&dt->panel_cv, dt->W, RD_PANEL_H);

    dt->dock_w = DOCK_W;
    dt->dock_h = DOCK_H;
    dt->dock_x = (dt->W - DOCK_W) / 2;
    dt->dock_y = dt->H - DOCK_H - 14;
    swa.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | LeaveWindowMask;
    dt->dock_win = XCreateWindow(dpy, dt->g.root, dt->dock_x, dt->dock_y, DOCK_W, DOCK_H, 0,
                                 CopyFromParent, InputOutput, CopyFromParent, mask, &swa);
    shape_round(dt, dt->dock_win, DOCK_W, DOCK_H, 18);
    XMapWindow(dpy, dt->dock_win);
    cv_init(&dt->dock_cv, DOCK_W, DOCK_H);

    swa.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | LeaveWindowMask;
    dt->menu_win = XCreateWindow(dpy, dt->g.root, 8, RD_PANEL_H + 2, MENU_W, MENU_H, 0,
                                 CopyFromParent, InputOutput, CopyFromParent, mask, &swa);
    shape_round(dt, dt->menu_win, MENU_W, MENU_H, 14);
    cv_init(&dt->menu_cv, MENU_W, MENU_H);
    XSelectInput(dpy, dt->g.root, SubstructureRedirectMask | SubstructureNotifyMask);
    XSync(dpy, False);
}

static void auto_open(Desktop *dt)
{
    const char *env = getenv("REUNIX_DESKTOP_OPEN");
    char buf[256];
    const char *p;
    char *q;
    if (!env || !env[0]) return;
    strncpy(buf, env, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    p = buf;
    while (*p) {
        q = strchr(p, ',');
        if (q) *q = 0;
        while (*p == ' ' || *p == '\t') p++;
        if (strcmp(p, "files") == 0) rd_launch_app(dt, RD_ACTION_FILES);
        else if (strcmp(p, "editor") == 0) rd_launch_app(dt, RD_ACTION_EDITOR);
        else if (strcmp(p, "info") == 0) rd_launch_app(dt, RD_ACTION_INFO);
        else if (strcmp(p, "terminal") == 0) rd_launch_app(dt, RD_ACTION_TERM);
        else if (strcmp(p, "vi") == 0) rd_launch_app(dt, RD_ACTION_VI);
        if (!q) break;
        p = q + 1;
    }
}

static void handle_button_press(Desktop *dt, XButtonEvent *ev) /* NOSONAR */
{
    Display *dpy = dt->g.dpy;
    Window win = ev->window;
    if (win == dt->desktop_win) {
        int i;
        hide_menu(dt);
        for (i = 0; i < 5; i++) { /* NOSONAR */
            int ix = 44;
            int iy = 62 + i * 112;
            if (ev->x >= ix - 10 && ev->x <= ix + 70 && ev->y >= iy - 10 && ev->y <= iy + 80) {
                rd_launch_app(dt, desk_icon_action[i]);
                break;
            }
        }
        return;
    }
    if (win == dt->panel_win) {
        if (ev->x >= dt->menu_btn_x && ev->x <= dt->menu_btn_x + dt->menu_btn_w &&
            ev->y >= dt->menu_btn_y && ev->y <= dt->menu_btn_y + dt->menu_btn_h) {
            if (dt->menu_open) hide_menu(dt); else show_menu(dt);
            return;
        }
        hide_menu(dt);
        {
            int i;
            for (i = 0; i < dt->task_count; i++) { /* NOSONAR */
                if (ev->x >= dt->task_x[i] && ev->x <= dt->task_x[i] + dt->task_w[i] && ev->y >= 6 && ev->y <= 32) {
                    int wi = dt->task_win[i];
                    if (dt->wins[wi].minimized) { /* NOSONAR */
                        dt->wins[wi].minimized = 0;
                        XMapWindow(dpy, dt->wins[wi].frame);
                        focus_win(dt, wi);
                    } else if (dt->focus == wi) {
                        minimize_win(dt, wi);
                    } else {
                        focus_win(dt, wi);
                    }
                    return;
                }
            }
        }
        return;
    }
    if (win == dt->dock_win) {
        int i;
        hide_menu(dt);
        for (i = 0; i < 4; i++) { /* NOSONAR */
            int bx = 16 + i * 56;
            if (ev->x >= bx - 4 && ev->x <= bx + 44 && ev->y >= 8 && ev->y <= 56) {
                rd_launch_app(dt, dock_icon_action[i]);
                break;
            }
        }
        return;
    }
    if (win == dt->menu_win) {
        int i = (ev->y - 54) / 52;
        if (ev->y >= 54 && i >= 0 && i < RD_NUM_ACTIONS) {
            hide_menu(dt);
            rd_launch_app(dt, menu_defs[i].action);
        }
        return;
    }
    {
        int idx = find_frame(dt, win);
        if (idx >= 0) {
            Win *w = &dt->wins[idx];
            hide_menu(dt);
            focus_win(dt, idx);
            if (ev->y <= RD_TITLE_H) {
                int cy = RD_TITLE_H / 2;
                int dx_close = ev->x - (w->w - 22);
                int dx_max = ev->x - (w->w - 46);
                int dx_min = ev->x - (w->w - 70);
                if (dx_close * dx_close + (ev->y - cy) * (ev->y - cy) <= 121) {
                    close_win(dt, idx);
                    return;
                }
                if (dx_max * dx_max + (ev->y - cy) * (ev->y - cy) <= 121) {
                    maximize_toggle(dt, idx);
                    return;
                }
                if (dx_min * dx_min + (ev->y - cy) * (ev->y - cy) <= 121) {
                    minimize_win(dt, idx);
                    return;
                }
                dt->drag_mode = 1;
                dt->drag_win = idx;
                dt->drag_dx = ev->x_root - w->x;
                dt->drag_dy = ev->y_root - w->y;
                XGrabPointer(dpy, w->frame, True, ButtonMotionMask | ButtonReleaseMask,
                             GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
            } else if (ev->x >= w->w - 22 && ev->y >= w->h - 22) {
                dt->drag_mode = 2;
                dt->drag_win = idx;
                dt->drag_dx = ev->x_root;
                dt->drag_dy = ev->y_root;
                dt->drag_w = w->cw;
                dt->drag_h = w->ch;
                XGrabPointer(dpy, w->frame, True, ButtonMotionMask | ButtonReleaseMask,
                             GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
            }
            return;
        }
        idx = find_client(dt, win);
        if (idx >= 0) {
            Win *w = &dt->wins[idx];
            hide_menu(dt);
            focus_win(dt, idx);
            if (w->internal && w->app == RD_APP_FILES) app_files_click(dt, idx, ev->x, ev->y, ev->button);
        }
    }
}

static void handle_motion(Desktop *dt, XMotionEvent *ev) /* NOSONAR */
{
    if (dt->drag_mode == 1 && dt->drag_win >= 0) {
        Win *w = &dt->wins[dt->drag_win];
        int nx = ev->x_root - dt->drag_dx;
        int ny = ev->y_root - dt->drag_dy;
        if (ny < RD_PANEL_H) ny = RD_PANEL_H;
        if (nx > dt->W - 100) nx = dt->W - 100;
        if (nx < -w->w + 100) nx = -w->w + 100;
        if (ny > dt->H - 60) ny = dt->H - 60;
        w->x = nx; w->y = ny;
        XMoveWindow(dt->g.dpy, w->frame, nx, ny);
        return;
    }
    if (dt->drag_mode == 2 && dt->drag_win >= 0) {
        int nw = dt->drag_w + (ev->x_root - dt->drag_dx);
        int nh = dt->drag_h + (ev->y_root - dt->drag_dy);
        if (nw < 300) nw = 300;
        if (nh < 180) nh = 180;
        if (dt->wins[dt->drag_win].x + nw + 2 * RD_BORDER > dt->W) nw = dt->W - dt->wins[dt->drag_win].x - 2 * RD_BORDER;
        if (dt->wins[dt->drag_win].y + nh + RD_TITLE_H + RD_BORDER > dt->H) nh = dt->H - dt->wins[dt->drag_win].y - RD_TITLE_H - RD_BORDER;
        resize_frame(dt, dt->drag_win, nw, nh);
        return;
    }
    if (ev->window == dt->panel_win) {
        int h = -2;
        int i;
        if (ev->x >= dt->menu_btn_x && ev->x <= dt->menu_btn_x + dt->menu_btn_w &&
            ev->y >= dt->menu_btn_y && ev->y <= dt->menu_btn_y + dt->menu_btn_h) h = -1;
        for (i = 0; i < dt->task_count; i++) /* NOSONAR */
            if (ev->x >= dt->task_x[i] && ev->x <= dt->task_x[i] + dt->task_w[i] && ev->y >= 6 && ev->y <= 32) h = i;
        if (h != dt->panel_hover) { dt->panel_hover = h; rd_draw_panel(dt); }
    } else if (ev->window == dt->dock_win) {
        int h = -1;
        int i;
        for (i = 0; i < 4; i++) { /* NOSONAR */
            int bx = 16 + i * 56;
            if (ev->x >= bx - 4 && ev->x <= bx + 44 && ev->y >= 8 && ev->y <= 56) h = i;
        }
        if (h != dt->dock_hover) { dt->dock_hover = h; rd_draw_dock(dt); }
    } else if (ev->window == dt->menu_win) {
        int h = -1;
        if (ev->y >= 54) {
            int i = (ev->y - 54) / 52;
            if (i >= 0 && i < RD_NUM_ACTIONS) h = i;
        }
        if (h != dt->menu_hover) { dt->menu_hover = h; rd_draw_menu(dt); }
    }
}

static void handle_configure_request(Desktop *dt, XConfigureRequestEvent *ev)
{
    Display *dpy = dt->g.dpy;
    int idx = find_client(dt, ev->window);
    if (idx >= 0) {
        Win *w = &dt->wins[idx];
        int cw = w->cw;
        int ch = w->ch;
        if (ev->value_mask & CWWidth) cw = ev->width;
        if (ev->value_mask & CWHeight) ch = ev->height;
        if (ev->value_mask & (CWWidth | CWHeight)) resize_frame(dt, idx, cw, ch);
        if (ev->value_mask & CWX || ev->value_mask & CWY) {
            int nx = (ev->value_mask & CWX) ? ev->x : w->x;
            int ny = (ev->value_mask & CWY) ? ev->y : w->y;
            if (ny < RD_PANEL_H) ny = RD_PANEL_H;
            w->x = nx; w->y = ny;
            XMoveWindow(dpy, w->frame, nx, ny);
        }
        if (ev->value_mask & CWStackMode) XRaiseWindow(dpy, w->frame);
        return;
    }
    {
        XWindowChanges wc;
        memset(&wc, 0, sizeof(wc));
        wc.x = ev->x; wc.y = ev->y; wc.width = ev->width; wc.height = ev->height;
        wc.border_width = ev->border_width; wc.sibling = ev->above; wc.stack_mode = ev->detail;
        XConfigureWindow(dpy, ev->window, (unsigned int)ev->value_mask, &wc);
    }
}

static void manage_external(Desktop *dt, Window win)
{
    Display *dpy = dt->g.dpy;
    XWindowAttributes wa;
    int idx;
    Win *w;
    char *name = 0;
    if (find_client(dt, win) >= 0) return;
    if (win == dt->desktop_win || win == dt->panel_win || win == dt->dock_win || win == dt->menu_win) return;
    if (XGetWindowAttributes(dpy, win, &wa) == 0) return;
    if (wa.override_redirect) { XMapWindow(dpy, win); return; }
    idx = win_alloc(dt);
    if (idx < 0) { XMapWindow(dpy, win); return; }
    w = &dt->wins[idx];
    memset(w, 0, sizeof(*w));
    w->used = 1;
    w->internal = 0;
    w->app = RD_APP_EXT;
    w->client = win;
    w->cw = wa.width;
    w->ch = wa.height;
    w->x = wa.x;
    w->y = wa.y;
    if (w->x <= 0 && w->y <= 0) {
        w->x = 150 + 30 * (idx % 6);
        w->y = 90 + 30 * (idx % 6);
    }
    if (w->cw < 200) w->cw = 200;
    if (w->ch < 120) w->ch = 120;
    if (XFetchName(dpy, win, &name) && name) {
        strncpy(w->title, name, sizeof(w->title) - 1);
        XFree(name);
    } else {
        strcpy(w->title, "Application");
    }
    XAddToSaveSet(dpy, win);
    setup_frame(dt, idx, w->cw, w->ch, w->x, w->y);
    XSetInputFocus(dpy, win, RevertToPointerRoot, CurrentTime);
    focus_win(dt, idx);
}

static void handle_event(Desktop *dt, XEvent *ev) /* NOSONAR */
{
    Display *dpy = dt->g.dpy;
    switch (ev->type) {
    case Expose:
        if (ev->xexpose.count != 0) break;
        if (ev->xexpose.window == dt->desktop_win) rd_present(&dt->g, dt->desktop_win, &dt->desktop_cv);
        else if (ev->xexpose.window == dt->panel_win) rd_draw_panel(dt);
        else if (ev->xexpose.window == dt->dock_win) rd_draw_dock(dt);
        else if (ev->xexpose.window == dt->menu_win) rd_draw_menu(dt);
        else {
            int idx = find_frame(dt, ev->xexpose.window);
            if (idx >= 0) draw_titlebar(dt, idx);
            else {
                idx = find_client(dt, ev->xexpose.window);
                if (idx >= 0 && dt->wins[idx].internal) rd_win_redraw(dt, idx); /* NOSONAR */
            }
        }
        break;
    case MapRequest:
        manage_external(dt, ev->xmaprequest.window);
        break;
    case ConfigureRequest:
        handle_configure_request(dt, &ev->xconfigurerequest);
        break;
    case UnmapNotify: {
        int idx = find_client(dt, ev->xunmap.window);
        if (idx >= 0) {
            Win *w = &dt->wins[idx];
            if (!w->mapping && !w->ignore_unmap && !w->minimized && ev->xunmap.event != w->frame) {
                w->used = 0;
                if (w->frame) XDestroyWindow(dpy, w->frame); /* NOSONAR */
                w->frame = 0;
                cv_free(&w->cv);
                cv_free(&w->title_cv);
                if (dt->focus == idx) { dt->focus = -1; focus_win(dt, -1); } /* NOSONAR */
                rd_draw_panel(dt);
                rd_draw_dock(dt);
            }
        }
        break;
    }
    case DestroyNotify: {
        int idx = find_client(dt, ev->xdestroywindow.window);
        if (idx >= 0) {
            Win *w = &dt->wins[idx];
            w->used = 0;
            if (w->frame) XDestroyWindow(dpy, w->frame);
            w->frame = 0;
            w->client = 0;
            cv_free(&w->cv);
            cv_free(&w->title_cv);
            if (dt->focus == idx) { dt->focus = -1; focus_win(dt, -1); }
            rd_draw_panel(dt);
            rd_draw_dock(dt);
        }
        break;
    }
    case PropertyNotify: {
        int idx = find_client(dt, ev->xproperty.window);
        if (idx >= 0 && ev->xproperty.atom == XA_WM_NAME) {
            Win *w = &dt->wins[idx];
            char *name = 0;
            if (XFetchName(dpy, w->client, &name) && name) {
                strncpy(w->title, name, sizeof(w->title) - 1);
                w->title[sizeof(w->title) - 1] = 0;
                XFree(name);
                draw_titlebar(dt, idx);
                rd_draw_panel(dt);
            }
        }
        break;
    }
    case ButtonPress:
        handle_button_press(dt, &ev->xbutton);
        break;
    case ButtonRelease:
        if (dt->drag_mode) {
            dt->drag_mode = 0;
            dt->drag_win = -1;
            XUngrabPointer(dpy, CurrentTime);
        }
        break;
    case MotionNotify:
        handle_motion(dt, &ev->xmotion);
        break;
    case KeyPress: {
        int idx = find_client(dt, ev->xkey.window);
        if (idx >= 0 && dt->wins[idx].internal && dt->wins[idx].app == RD_APP_EDITOR)
            app_editor_key(dt, idx, &ev->xkey);
        break;
    }
    case LeaveNotify:
        if (ev->xcrossing.window == dt->panel_win && dt->panel_hover != -2) { dt->panel_hover = -2; rd_draw_panel(dt); }
        if (ev->xcrossing.window == dt->dock_win && dt->dock_hover != -1) { dt->dock_hover = -1; rd_draw_dock(dt); }
        if (ev->xcrossing.window == dt->menu_win && dt->menu_hover != -1) { dt->menu_hover = -1; rd_draw_menu(dt); }
        break;
    default:
        break;
    }
}

int main(int argc, char **argv)
{
    Desktop *dt;
    RApp *a;
    int xfd;
    int running = 1;
    (void)argc;
    (void)argv;
    dt = (Desktop *)calloc(1, sizeof(Desktop));
    if (!dt) return 1;
    a = &dt->g;
    if (rd_init(a, 0)) return 1;
    XSetErrorHandler(ignore_xerr);
    fcntl(ConnectionNumber(a->dpy), F_SETFD, FD_CLOEXEC);
    dt->W = a->width;
    dt->H = a->height;
    dt->focus = -1;
    dt->menu_hover = -1;
    dt->panel_hover = -2;
    dt->dock_hover = -1;
    dt->last_clock_min = -1;
    create_windows(dt);
    draw_desktop(dt);
    rd_draw_panel(dt);
    rd_draw_dock(dt);
    auto_open(dt);
    xfd = ConnectionNumber(a->dpy);
    while (running) {
        fd_set fds;
        struct timeval tv;
        int maxfd = xfd;
        FD_ZERO(&fds);
        FD_SET(xfd, &fds);
        tv.tv_sec = 1;
        tv.tv_usec = 0;
        if (select(maxfd + 1, &fds, 0, 0, &tv) < 0) break;
        while (XPending(a->dpy)) {
            XEvent ev;
            XNextEvent(a->dpy, &ev);
            handle_event(dt, &ev);
        }
        {
            time_t now = time(0);
            struct tm tmv;
            const struct tm *tm;
            localtime_r(&now, &tmv);
            tm = &tmv;
            if (tm->tm_min != dt->last_clock_min) {
                dt->last_clock_min = tm->tm_min;
                rd_draw_panel(dt);
            }
        }
    }
    return 0;
}
