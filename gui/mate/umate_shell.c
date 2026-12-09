/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_gfx.h"
#include "umate/umate_theme.h"
#include "umate/umate_wm.h"
#include "reunix/v7_devices.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <v7_sys.h>

static umate_wm wm;
static umate_app *apps[UMATE_MAX_APPS];
static int app_total;

static uint32_t band_buf[UMATE_SCREEN_W * UMATE_BAND_H];
static int fb_fd = -1;
static int mouse_x = UMATE_SCREEN_W / 2;
static int mouse_y = UMATE_SCREEN_H / 2;
static uint8_t prev_buttons;
static bool dirty = true;

/* Top MATE panel menus: -1=none, 0=Applications, 1=Places, 2=System */
static int open_menu = -1;
static int selected_icon = -1;
static int last_click_icon = -1;
static int32_t last_click_sec;

/* Desktop right-click context menu */
static bool ctx_open;
static int ctx_x;
static int ctx_y;

static int32_t last_clock_sec = -1;
static char clock_str[16] = "00:00:00";
static int mem_pct;

static const char *const places_menu_paths[5] = {
    "/home/reunix", "/", "/tmp", "/etc", "/usr"
};

static const char *const places_menu_labels[5] = {
    "Home Folder", "Root Filesystem /", "/tmp", "/etc", "/usr"
};

static const char *const ctx_labels[5] = {
    "Open UTerminal Here",
    "Open UFiles",
    "Change Theme / Wallpaper",
    "Open UMonitor",
    "Refresh Desktop"
};

umate_wm *umate_shell_wm(void) { return &wm; }
void umate_shell_mark_dirty(void) { dirty = true; }
int umate_shell_fb_fd(void) { return fb_fd; }

uint32_t umate_shell_ticks_ms(void)
{
    return (uint32_t)v7_time(NULL) * 1000U;
}

void umate_app_register(umate_app *app)
{
    if (app != NULL && app_total < UMATE_MAX_APPS) {
        app->win_id = app_total;
        apps[app_total++] = app;
    }
}

int umate_app_count(void) { return app_total; }
umate_app *umate_app_at(int index) { return (index >= 0 && index < app_total) ? apps[index] : NULL; }

umate_app *umate_app_find(const char *id)
{
    int i;
    if (id == NULL)
        return NULL;
    for (i = 0; i < app_total; i++) {
        if (strcmp(apps[i]->id, id) == 0)
            return apps[i];
    }
    return NULL;
}

umate_app *umate_app_from_win(int win_id)
{
    return (win_id >= 0 && win_id < app_total && wm.windows[win_id].open) ? apps[win_id] : NULL;
}

void umate_app_launch(const char *id)
{
    umate_app *app = umate_app_find(id);
    int ox;
    int oy;

    if (app == NULL)
        return;
    if (wm.windows[app->win_id].open) {
        umate_wm_focus(&wm, app->win_id);
    } else {
        ox = 150 + (app->win_id % 5) * 34;
        oy = UMATE_TOP_PANEL_H + 28 + (app->win_id % 4) * 26;
        if (app->open_cb != NULL)
            app->open_cb(app);
        umate_wm_open(&wm, app->win_id, app->title, ox, oy, app->def_w, app->def_h);
    }
    dirty = true;
}

void umate_app_close_win(int win_id)
{
    umate_app *app = umate_app_from_win(win_id);
    if (app != NULL && app->close_cb != NULL)
        app->close_cb(app);
    umate_wm_close(&wm, win_id);
    dirty = true;
}

static void update_status_metrics(void)
{
    int32_t now = v7_time(NULL);
    uint32_t sod;
    struct reunix_mem_info minfo;

    if (now == last_clock_sec)
        return;
    last_clock_sec = now;
    sod = (uint32_t)(now >= 0 ? now : 0) % 86400U;
    (void)snprintf(clock_str, sizeof(clock_str), "%02u:%02u:%02u",
                   (sod / 3600U) % 24U, (sod / 60U) % 60U, sod % 60U);
    if (fb_fd >= 0 && v7_ioctl(fb_fd, REUNIX_FB_IOCTL_GET_MEM_INFO, &minfo) == 0 &&
        minfo.usable_pages > 0U) {
        mem_pct = (int)((minfo.used_pages * 100U) / minfo.usable_pages);
    }
    dirty = true;
}

static void icon_pos(int idx, int *ox, int *oy)
{
    int col = idx / 6;
    int row = idx % 6;
    *ox = 18 + col * 104;
    *oy = UMATE_TOP_PANEL_H + 18 + row * 94;
}

static int desktop_icon_at(int x, int y)
{
    int i;
    int n = app_total < 12 ? app_total : 12;

    for (i = 0; i < n; i++) {
        int ix;
        int iy;
        icon_pos(i, &ix, &iy);
        if (x >= ix && x < ix + 92 && y >= iy && y < iy + 78)
            return i;
    }
    return -1;
}

static void draw_top_panel(umate_canvas *cv)
{
    const umate_theme *th = umate_theme_current();
    char rbuf[32];
    int i;

    umate_fill_rect(cv, 0, 0, UMATE_SCREEN_W, UMATE_TOP_PANEL_H, th->panel);
    umate_fill_rect(cv, 0, UMATE_TOP_PANEL_H - 1, UMATE_SCREEN_W, 1, th->border);

    umate_draw_button(cv, 6, 3, 114, 22, "Applications", open_menu == 0, open_menu == 0);
    umate_draw_button(cv, 126, 3, 74, 22, "Places", open_menu == 1, open_menu == 1);
    umate_draw_button(cv, 206, 3, 74, 22, "System", open_menu == 2, open_menu == 2);

    /* Quick-launch icons */
    for (i = 0; i < app_total && i < 6; i++)
        umate_draw_icon(cv, 294 + i * 28, 4, 20, apps[i]->id);

    (void)snprintf(rbuf, sizeof(rbuf), "RAM %d%% | %s", mem_pct, clock_str);
    umate_draw_text(cv, UMATE_SCREEN_W - 156, 6, rbuf, th->panel_text);
}

static void draw_bot_panel(umate_canvas *cv)
{
    const umate_theme *th = umate_theme_current();
    int by = UMATE_SCREEN_H - UMATE_BOT_PANEL_H;
    int tx = 44;
    int i;

    umate_fill_rect(cv, 0, by, UMATE_SCREEN_W, UMATE_BOT_PANEL_H, th->panel);
    umate_fill_rect(cv, 0, by, UMATE_SCREEN_W, 1, th->border);
    umate_draw_button(cv, 6, by + 3, 30, 22, "D", wm.show_desktop, wm.show_desktop);

    for (i = 0; i < app_total && tx + 118 < UMATE_SCREEN_W - 120; i++) {
        if (!wm.windows[i].open)
            continue;
        umate_draw_button(cv, tx, by + 3, 112, 22, apps[i]->title,
                          wm.active_id == i && !wm.windows[i].minimized,
                          wm.active_id == i && !wm.windows[i].minimized);
        tx += 118;
    }

    for (i = 0; i < wm.workspace_count; i++) {
        char wb[4];
        int wx = UMATE_SCREEN_W - 110 + i * 26;
        (void)snprintf(wb, sizeof(wb), "%d", i + 1);
        umate_draw_button(cv, wx, by + 3, 22, 22, wb, wm.workspace == i, wm.workspace == i);
    }
}

static void draw_menus(umate_canvas *cv)
{
    const umate_theme *th = umate_theme_current();
    int i;

    if (open_menu == 0) {
        int mh = app_total * 24 + 8;
        umate_fill_rect(cv, 6, UMATE_TOP_PANEL_H, 236, mh, th->panel);
        umate_frame_rect(cv, 6, UMATE_TOP_PANEL_H, 236, mh, th->accent);
        for (i = 0; i < app_total; i++) {
            int ry = UMATE_TOP_PANEL_H + 4 + i * 24;
            umate_draw_icon(cv, 14, ry + 3, 16, apps[i]->id);
            umate_draw_text_limited(cv, 38, ry + 4, apps[i]->title, 22, th->panel_text);
        }
    } else if (open_menu == 1) {
        umate_fill_rect(cv, 126, UMATE_TOP_PANEL_H, 190, 5 * 24 + 8, th->panel);
        umate_frame_rect(cv, 126, UMATE_TOP_PANEL_H, 190, 5 * 24 + 8, th->accent);
        for (i = 0; i < 5; i++) {
            int ry = UMATE_TOP_PANEL_H + 4 + i * 24;
            umate_draw_text_limited(cv, 136, ry + 4, places_menu_labels[i], 20, th->panel_text);
        }
    } else if (open_menu == 2) {
        static const char *const sys_ids[4] = { "settings", "sysmon", "diskusage", "terminal" };
        static const char *const sys_lbls[4] = { "UControlCenter / Themes", "UMonitor / Tasks", "UDiskUsage", "UTerminal" };
        umate_fill_rect(cv, 206, UMATE_TOP_PANEL_H, 220, 4 * 24 + 8, th->panel);
        umate_frame_rect(cv, 206, UMATE_TOP_PANEL_H, 220, 4 * 24 + 8, th->accent);
        for (i = 0; i < 4; i++) {
            int ry = UMATE_TOP_PANEL_H + 4 + i * 24;
            umate_draw_icon(cv, 214, ry + 3, 16, sys_ids[i]);
            umate_draw_text_limited(cv, 238, ry + 4, sys_lbls[i], 21, th->panel_text);
        }
    }

    if (ctx_open) {
        umate_fill_rect(cv, ctx_x, ctx_y, 210, 5 * 24 + 8, th->panel);
        umate_frame_rect(cv, ctx_x, ctx_y, 210, 5 * 24 + 8, th->accent);
        for (i = 0; i < 5; i++)
            umate_draw_text_limited(cv, ctx_x + 10, ctx_y + 8 + i * 24, ctx_labels[i], 24, th->panel_text);
    }
}

static void render_frame(void)
{
    const umate_theme *th = umate_theme_current();
    int by;
    int i;

    if (fb_fd < 0)
        return;

    for (by = 0; by < UMATE_SCREEN_H; by += UMATE_BAND_H) {
        umate_canvas cv;
        struct reunix_fb_blit blit;
        int n_icons = app_total < 12 ? app_total : 12;

        cv.pixels = band_buf;
        cv.width = UMATE_SCREEN_W;
        cv.band_y = by;
        cv.band_h = (by + UMATE_BAND_H <= UMATE_SCREEN_H) ? UMATE_BAND_H : (UMATE_SCREEN_H - by);

        /* 1. Wallpaper */
        umate_draw_wallpaper(&cv, umate_wall_index());

        /* 2. Desktop Icons */
        for (i = 0; i < n_icons; i++) {
            int ix;
            int iy;
            icon_pos(i, &ix, &iy);
            if (iy + 78 <= by || iy >= by + cv.band_h)
                continue;
            if (selected_icon == i) {
                umate_fill_rect(&cv, ix, iy, 92, 78, th->select);
                umate_frame_rect(&cv, ix, iy, 92, 78, th->accent);
            } else {
                umate_frame_rect(&cv, ix, iy, 92, 78, th->border);
            }
            umate_draw_icon(&cv, ix + 30, iy + 8, 32, apps[i]->id);
            umate_draw_text_limited(&cv, ix + 6, iy + 50, apps[i]->title, 10,
                                    selected_icon == i ? th->select_text : th->panel_text);
        }

        /* 3. Marco-managed windows in z-order */
        for (i = 0; i < wm.z_count; i++) {
            int id = wm.z_order[i];
            const umate_window *win = &wm.windows[id];
            umate_app *app = apps[id];
            bool active = (wm.active_id == id);

            if (!umate_wm_is_visible(&wm, id))
                continue;
            if (win->y + win->h <= by || win->y >= by + cv.band_h)
                continue;

            /* Titlebar */
            umate_fill_rect(&cv, win->x, win->y, win->w, UMATE_TITLEBAR_H,
                            active ? th->title_active : th->title_inactive);
            umate_draw_text_limited(&cv, win->x + 10, win->y + 4, win->title,
                                    (win->w - 86) / 8, th->title_text);
            umate_draw_button(&cv, win->x + win->w - 66, win->y + 3, 18, 18, "_", false, false);
            umate_draw_button(&cv, win->x + win->w - 44, win->y + 3, 18, 18, "+", false, false);
            umate_draw_button(&cv, win->x + win->w - 22, win->y + 3, 18, 18, "X", false, true);

            /* Client area */
            if (app != NULL && app->draw_cb != NULL) {
                app->draw_cb(app, &cv, win->x, win->y + UMATE_TITLEBAR_H,
                             win->w, win->h - UMATE_TITLEBAR_H);
            }
            umate_frame_rect(&cv, win->x, win->y, win->w, win->h,
                             active ? th->accent : th->border);
        }

        /* 4. MATE Top & Bottom Panels + Popups + Cursor */
        draw_top_panel(&cv);
        draw_bot_panel(&cv);
        draw_menus(&cv);
        umate_draw_cursor(&cv, mouse_x, mouse_y);

        blit.x = 0;
        blit.y = by;
        blit.width = UMATE_SCREEN_W;
        blit.height = (reunix_u32)cv.band_h;
        blit.src_stride_pixels = UMATE_SCREEN_W;
        blit.pixels = band_buf;
        (void)v7_ioctl(fb_fd, REUNIX_FB_IOCTL_BLIT_RECT, &blit);
    }
    dirty = false;
}

static void handle_left_down(int mx, int my)
{
    int i;

    if (ctx_open) {
        if (mx >= ctx_x && mx < ctx_x + 210 && my >= ctx_y + 4 && my < ctx_y + 4 + 5 * 24) {
            int item = (my - ctx_y - 4) / 24;
            ctx_open = false;
            if (item == 0) umate_app_launch("terminal");
            else if (item == 1) umate_app_launch("files");
            else if (item == 2) umate_app_launch("settings");
            else if (item == 3) umate_app_launch("sysmon");
            dirty = true;
            return;
        }
        ctx_open = false;
        dirty = true;
    }

    /* 1. Active Dropdown Menu */
    if (open_menu == 0 && mx >= 6 && mx < 242 &&
        my >= UMATE_TOP_PANEL_H && my < UMATE_TOP_PANEL_H + 4 + app_total * 24) {
        int idx = (my - UMATE_TOP_PANEL_H - 4) / 24;
        open_menu = -1;
        if (idx >= 0 && idx < app_total)
            umate_app_launch(apps[idx]->id);
        dirty = true;
        return;
    }
    if (open_menu == 1 && mx >= 126 && mx < 316 &&
        my >= UMATE_TOP_PANEL_H && my < UMATE_TOP_PANEL_H + 4 + 5 * 24) {
        int idx = (my - UMATE_TOP_PANEL_H - 4) / 24;
        open_menu = -1;
        if (idx >= 0 && idx < 5) {
            (void)umate_fs_chdir(places_menu_paths[idx]);
            umate_app_launch("files");
        }
        dirty = true;
        return;
    }
    if (open_menu == 2 && mx >= 206 && mx < 426 &&
        my >= UMATE_TOP_PANEL_H && my < UMATE_TOP_PANEL_H + 4 + 4 * 24) {
        static const char *const sys_ids[4] = { "settings", "sysmon", "diskusage", "terminal" };
        int idx = (my - UMATE_TOP_PANEL_H - 4) / 24;
        open_menu = -1;
        if (idx >= 0 && idx < 4)
            umate_app_launch(sys_ids[idx]);
        dirty = true;
        return;
    }

    /* 2. Top Panel */
    if (my < UMATE_TOP_PANEL_H) {
        if (mx >= 6 && mx < 120) { open_menu = (open_menu == 0) ? -1 : 0; }
        else if (mx >= 126 && mx < 200) { open_menu = (open_menu == 1) ? -1 : 1; }
        else if (mx >= 206 && mx < 280) { open_menu = (open_menu == 2) ? -1 : 2; }
        else {
            open_menu = -1;
            for (i = 0; i < app_total && i < 6; i++) {
                if (mx >= 294 + i * 28 && mx < 294 + i * 28 + 22) {
                    umate_app_launch(apps[i]->id);
                    break;
                }
            }
        }
        dirty = true;
        return;
    }
    open_menu = -1;

    /* 3. Bottom Panel */
    if (my >= UMATE_SCREEN_H - UMATE_BOT_PANEL_H) {
        if (mx >= 6 && mx < 36) {
            umate_wm_toggle_show_desktop(&wm);
        } else if (mx >= UMATE_SCREEN_W - 110) {
            int ws = (mx - (UMATE_SCREEN_W - 110)) / 26;
            umate_wm_switch_ws(&wm, ws);
        } else {
            int tx = 44;
            for (i = 0; i < app_total; i++) {
                if (!wm.windows[i].open)
                    continue;
                if (mx >= tx && mx < tx + 112) {
                    if (wm.active_id == i && !wm.windows[i].minimized)
                        umate_wm_minimize(&wm, i);
                    else
                        umate_wm_focus(&wm, i);
                    break;
                }
                tx += 118;
            }
        }
        dirty = true;
        return;
    }

    /* 4. Windows */
    {
        umate_hit_zone zone;
        int wid = umate_wm_top_at(&wm, mx, my, &zone);
        if (wid >= 0) {
            umate_app *app = umate_app_from_win(wid);
            umate_wm_focus(&wm, wid);
            if (zone == UMATE_HIT_BTN_CLOSE)
                umate_app_close_win(wid);
            else if (zone == UMATE_HIT_BTN_MIN)
                umate_wm_minimize(&wm, wid);
            else if (zone == UMATE_HIT_BTN_MAX)
                umate_wm_toggle_max(&wm, wid);
            else if (zone == UMATE_HIT_TITLEBAR)
                umate_wm_begin_drag(&wm, wid, mx, my);
            else if (zone == UMATE_HIT_CLIENT && app != NULL && app->click_cb != NULL)
                app->click_cb(app, mx - wm.windows[wid].x,
                              my - wm.windows[wid].y - UMATE_TITLEBAR_H, 1, false);
            dirty = true;
            return;
        }
    }

    /* 5. Desktop Icons (single-click select, real double-click launch) */
    {
        int icon = desktop_icon_at(mx, my);
        int32_t now = v7_time(NULL);

        if (icon >= 0) {
            bool dbl = (last_click_icon == icon && (now - last_click_sec) <= 1);
            selected_icon = icon;
            if (dbl) {
                last_click_icon = -1;
                umate_app_launch(apps[icon]->id);
            } else {
                last_click_icon = icon;
                last_click_sec = now;
            }
        } else {
            selected_icon = -1;
            last_click_icon = -1;
        }
        dirty = true;
    }
}

void umate_shell_run(int fb_descriptor, int mouse_fd, int kbd_fd)
{
    struct reunix_mouse_event mev;
    struct reunix_kbd_event kev;

    fb_fd = fb_descriptor;
    umate_wm_init(&wm, UMATE_SCREEN_W, UMATE_SCREEN_H);
    update_status_metrics();
    render_frame();

    for (;;) {
        int i;

        while (mouse_fd >= 0 && v7_read(mouse_fd, &mev, sizeof(mev)) == (int)sizeof(mev)) {
            uint8_t pressed = (uint8_t)(mev.buttons & ~prev_buttons);
            uint8_t released = (uint8_t)(prev_buttons & ~mev.buttons);

            if (mev.delta_x != 0 || mev.delta_y != 0) {
                mouse_x += mev.delta_x;
                mouse_y += mev.delta_y;
                if (mouse_x < 0) mouse_x = 0;
                if (mouse_x >= UMATE_SCREEN_W) mouse_x = UMATE_SCREEN_W - 1;
                if (mouse_y < 0) mouse_y = 0;
                if (mouse_y >= UMATE_SCREEN_H) mouse_y = UMATE_SCREEN_H - 1;
                if (wm.drag_id >= 0)
                    umate_wm_drag_to(&wm, mouse_x, mouse_y);
                dirty = true;
            }
            if ((pressed & 0x01U) != 0U)
                handle_left_down(mouse_x, mouse_y);
            if ((pressed & 0x02U) != 0U) {
                ctx_open = true;
                ctx_x = mouse_x + 210 > UMATE_SCREEN_W ? UMATE_SCREEN_W - 210 : mouse_x;
                ctx_y = mouse_y + 130 > UMATE_SCREEN_H ? UMATE_SCREEN_H - 130 : mouse_y;
                dirty = true;
            }
            if ((released & 0x01U) != 0U && wm.drag_id >= 0) {
                umate_wm_end_drag(&wm);
                dirty = true;
            }
            prev_buttons = mev.buttons;
        }

        while (kbd_fd >= 0 && v7_read(kbd_fd, &kev, sizeof(kev)) == (int)sizeof(kev)) {
            if (!kev.pressed)
                continue;
            if (kev.scancode == 0x01U) {
                open_menu = -1;
                ctx_open = false;
                dirty = true;
            } else if (wm.active_id >= 0) {
                umate_app *app = umate_app_from_win(wm.active_id);
                if (app != NULL && app->key_cb != NULL) {
                    app->key_cb(app, (uint16_t)kev.scancode, (char)kev.ascii, kev.modifiers);
                    dirty = true;
                }
            }
        }

        update_status_metrics();
        for (i = 0; i < app_total; i++) {
            if (wm.windows[i].open && apps[i]->tick_cb != NULL)
                apps[i]->tick_cb(apps[i]);
        }

        if (dirty)
            render_frame();
        if (fb_fd >= 0)
            (void)v7_ioctl(fb_fd, REUNIX_FB_IOCTL_WAIT_TICK, NULL);
    }
}
