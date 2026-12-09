/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_wm.h"

#include <stddef.h>
#include <string.h>

void umate_wm_init(umate_wm *wm, int screen_w, int screen_h)
{
    if (wm == NULL)
        return;
    memset(wm, 0, sizeof(*wm));
    wm->screen_w = screen_w;
    wm->screen_h = screen_h;
    wm->active_id = -1;
    wm->workspace_count = 4;
    wm->drag_id = -1;
}

static void remove_z(umate_wm *wm, int id)
{
    int i;
    int pos = -1;

    for (i = 0; i < wm->z_count; i++) {
        if (wm->z_order[i] == id) {
            pos = i;
            break;
        }
    }
    if (pos < 0)
        return;
    for (i = pos + 1; i < wm->z_count; i++)
        wm->z_order[i - 1] = wm->z_order[i];
    wm->z_count--;
}

void umate_wm_focus(umate_wm *wm, int id)
{
    if (wm == NULL || id < 0 || id >= UMATE_MAX_WINDOWS || !wm->windows[id].open)
        return;
    wm->windows[id].minimized = false;
    wm->show_desktop = false;
    remove_z(wm, id);
    if (wm->z_count < UMATE_MAX_WINDOWS)
        wm->z_order[wm->z_count++] = id;
    wm->active_id = id;
}

void umate_wm_open(umate_wm *wm, int id, const char *title, int x, int y, int w, int h)
{
    umate_window *win;

    if (wm == NULL || id < 0 || id >= UMATE_MAX_WINDOWS)
        return;
    win = &wm->windows[id];
    win->id = id;
    win->title = title;
    win->x = x;
    win->y = y < UMATE_TOP_PANEL_H ? UMATE_TOP_PANEL_H : y;
    win->w = w;
    win->h = h;
    win->open = true;
    win->minimized = false;
    win->maximized = false;
    win->workspace = wm->workspace;
    umate_wm_focus(wm, id);
}

void umate_wm_close(umate_wm *wm, int id)
{
    if (wm == NULL || id < 0 || id >= UMATE_MAX_WINDOWS)
        return;
    wm->windows[id].open = false;
    wm->windows[id].minimized = false;
    wm->windows[id].maximized = false;
    remove_z(wm, id);
    if (wm->drag_id == id)
        wm->drag_id = -1;
    if (wm->active_id == id)
        wm->active_id = wm->z_count > 0 ? wm->z_order[wm->z_count - 1] : -1;
}

void umate_wm_minimize(umate_wm *wm, int id)
{
    if (wm == NULL || id < 0 || id >= UMATE_MAX_WINDOWS || !wm->windows[id].open)
        return;
    wm->windows[id].minimized = true;
    if (wm->active_id == id)
        wm->active_id = -1;
}

void umate_wm_toggle_max(umate_wm *wm, int id)
{
    umate_window *win;

    if (wm == NULL || id < 0 || id >= UMATE_MAX_WINDOWS || !wm->windows[id].open)
        return;
    win = &wm->windows[id];
    if (!win->maximized) {
        win->save_x = win->x;
        win->save_y = win->y;
        win->save_w = win->w;
        win->save_h = win->h;
        win->x = 0;
        win->y = UMATE_TOP_PANEL_H;
        win->w = wm->screen_w;
        win->h = wm->screen_h - UMATE_TOP_PANEL_H - UMATE_BOT_PANEL_H;
        win->maximized = true;
    } else {
        win->x = win->save_x;
        win->y = win->save_y;
        win->w = win->save_w;
        win->h = win->save_h;
        win->maximized = false;
    }
    umate_wm_focus(wm, id);
}

void umate_wm_switch_ws(umate_wm *wm, int ws)
{
    if (wm == NULL || ws < 0 || ws >= wm->workspace_count)
        return;
    wm->workspace = ws;
    wm->show_desktop = false;
}

void umate_wm_toggle_show_desktop(umate_wm *wm)
{
    if (wm != NULL)
        wm->show_desktop = !wm->show_desktop;
}

void umate_wm_begin_drag(umate_wm *wm, int id, int mx, int my)
{
    if (wm == NULL || id < 0 || id >= UMATE_MAX_WINDOWS ||
        !wm->windows[id].open || wm->windows[id].maximized) {
        return;
    }
    wm->drag_id = id;
    wm->drag_off_x = mx - wm->windows[id].x;
    wm->drag_off_y = my - wm->windows[id].y;
    umate_wm_focus(wm, id);
}

void umate_wm_drag_to(umate_wm *wm, int mx, int my)
{
    umate_window *win;
    int ny;
    int nx;

    if (wm == NULL || wm->drag_id < 0 || wm->drag_id >= UMATE_MAX_WINDOWS)
        return;
    win = &wm->windows[wm->drag_id];
    nx = mx - wm->drag_off_x;
    ny = my - wm->drag_off_y;
    if (nx < 0)
        nx = 0;
    if (nx + win->w > wm->screen_w)
        nx = wm->screen_w - win->w;
    if (ny < UMATE_TOP_PANEL_H)
        ny = UMATE_TOP_PANEL_H;
    if (ny + win->h > wm->screen_h - UMATE_BOT_PANEL_H)
        ny = wm->screen_h - UMATE_BOT_PANEL_H - win->h;
    win->x = nx;
    win->y = ny;
}

void umate_wm_end_drag(umate_wm *wm)
{
    if (wm != NULL)
        wm->drag_id = -1;
}

bool umate_wm_is_visible(const umate_wm *wm, int id)
{
    const umate_window *win;

    if (wm == NULL || id < 0 || id >= UMATE_MAX_WINDOWS)
        return false;
    win = &wm->windows[id];
    return win->open && !win->minimized && !wm->show_desktop &&
           win->workspace == wm->workspace;
}

int umate_wm_top_at(const umate_wm *wm, int mx, int my, umate_hit_zone *out_zone)
{
    int i;

    if (out_zone != NULL)
        *out_zone = UMATE_HIT_NONE;
    if (wm == NULL)
        return -1;

    for (i = wm->z_count - 1; i >= 0; i--) {
        int id = wm->z_order[i];
        const umate_window *win = &wm->windows[id];

        if (!umate_wm_is_visible(wm, id))
            continue;
        if (mx < win->x || mx >= win->x + win->w ||
            my < win->y || my >= win->y + win->h) {
            continue;
        }
        if (out_zone != NULL) {
            if (my < win->y + UMATE_TITLEBAR_H) {
                int right = win->x + win->w;
                if (mx >= right - 22 && mx < right - 4)
                    *out_zone = UMATE_HIT_BTN_CLOSE;
                else if (mx >= right - 44 && mx < right - 24)
                    *out_zone = UMATE_HIT_BTN_MAX;
                else if (mx >= right - 66 && mx < right - 46)
                    *out_zone = UMATE_HIT_BTN_MIN;
                else
                    *out_zone = UMATE_HIT_TITLEBAR;
            } else {
                *out_zone = UMATE_HIT_CLIENT;
            }
        }
        return id;
    }
    return -1;
}
