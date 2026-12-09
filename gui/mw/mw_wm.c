/* ReUnix project code; not part of original Research Unix V7.
 *
 * Pure-C11 window management state engine: tiling/snapping, maximize/minimize,
 * virtual desktops, sticky windows, always-on-top z-order, Alt+Tab cycling,
 * show-desktop toggle, and taskbar overflow scrolling.
 */

#include <string.h>

#include "mw/mw_wm.h"

static void clamp_rect_to_work(const mw_wm_state *st, int *x, int *y, int *w, int *h)
{
    int wx, wy, ww, wh;

    mw_wm_work_area(st, &wx, &wy, &ww, &wh);
    if (*w < MW_WM_MIN_W)
        *w = MW_WM_MIN_W;
    if (*h < MW_WM_MIN_H)
        *h = MW_WM_MIN_H;
    if (*w > ww)
        *w = ww;
    if (*h > wh)
        *h = wh;
    if (*x < wx)
        *x = wx;
    if (*y < wy)
        *y = wy;
    if (*x + *w > wx + ww)
        *x = wx + ww - *w;
    if (*y + *h > wy + wh)
        *y = wy + wh - *h;
}

static int find_slot(const mw_wm_state *st, int id)
{
    int i;

    if (st == NULL || id < 0)
        return -1;
    for (i = 0; i < MW_WM_MAX_WINDOWS; i++) {
        if (st->wins[i].open && st->wins[i].id == id)
            return i;
    }
    return -1;
}

static void save_restore_geom(mw_wm_window *win)
{
    if (!win->maximized && win->snap == MW_SNAP_NONE) {
        win->restore_x = win->x;
        win->restore_y = win->y;
        win->restore_w = win->w;
        win->restore_h = win->h;
    }
}

void mw_wm_init(mw_wm_state *st, int screen_w, int screen_h, int panel_h)
{
    if (st == NULL)
        return;
    memset(st, 0, sizeof(*st));
    st->active_id = -1;
    st->current_workspace = 0;
    st->workspace_count = MW_WM_MAX_WORKSPACES;
    st->screen_w = screen_w > 0 ? screen_w : 1280;
    st->screen_h = screen_h > 0 ? screen_h : 720;
    st->panel_h = panel_h > 0 ? panel_h : 38;
    st->panel_pos = MW_PANEL_BOTTOM;
    st->snap_enabled = true;
    st->next_z = 1;
}

void mw_wm_work_area(const mw_wm_state *st, int *wx, int *wy, int *ww, int *wh)
{
    int x = 0;
    int y = 0;
    int w = 1280;
    int h = 682;

    if (st != NULL) {
        w = st->screen_w;
        h = st->screen_h - st->panel_h;
        if (st->panel_pos == MW_PANEL_TOP)
            y = st->panel_h;
    }
    if (wx != NULL)
        *wx = x;
    if (wy != NULL)
        *wy = y;
    if (ww != NULL)
        *ww = w;
    if (wh != NULL)
        *wh = h;
}

mw_wm_window *mw_wm_find(mw_wm_state *st, int id)
{
    int idx = find_slot(st, id);
    return idx >= 0 ? &st->wins[idx] : NULL;
}

const mw_wm_window *mw_wm_find_const(const mw_wm_state *st, int id)
{
    int idx = find_slot(st, id);
    return idx >= 0 ? &st->wins[idx] : NULL;
}

bool mw_wm_open_window(mw_wm_state *st, int id, int x, int y, int w, int h)
{
    mw_wm_window *existing = mw_wm_find(st, id);
    int i;

    if (st == NULL || id < 0)
        return false;
    if (existing != NULL) {
        mw_wm_restore_window(st, id);
        return true;
    }
    for (i = 0; i < MW_WM_MAX_WINDOWS; i++) {
        if (!st->wins[i].open) {
            mw_wm_window *win = &st->wins[i];
            memset(win, 0, sizeof(*win));
            clamp_rect_to_work(st, &x, &y, &w, &h);
            win->id = id;
            win->open = true;
            win->workspace = st->current_workspace;
            win->x = x;
            win->y = y;
            win->w = w;
            win->h = h;
            win->restore_x = x;
            win->restore_y = y;
            win->restore_w = w;
            win->restore_h = h;
            st->show_desktop_active = false;
            mw_wm_focus_window(st, id);
            return true;
        }
    }
    return false;
}

void mw_wm_close_window(mw_wm_state *st, int id)
{
    mw_wm_window *win = mw_wm_find(st, id);
    int best_id = -1;
    int best_z = -1;
    int i;

    if (win == NULL)
        return;
    win->open = false;
    if (st->active_id == id) {
        for (i = 0; i < MW_WM_MAX_WINDOWS; i++) {
            mw_wm_window *cand = &st->wins[i];
            if (cand->open && !cand->minimized && mw_wm_is_visible(st, cand->id) &&
                cand->z_order > best_z) {
                best_z = cand->z_order;
                best_id = cand->id;
            }
        }
        st->active_id = best_id;
    }
}

void mw_wm_focus_window(mw_wm_state *st, int id)
{
    mw_wm_window *win = mw_wm_find(st, id);

    if (win == NULL)
        return;
    if (!win->sticky && win->workspace != st->current_workspace)
        st->current_workspace = win->workspace;
    win->minimized = false;
    win->z_order = st->next_z++;
    if (win->always_on_top)
        win->z_order += 1000;
    st->active_id = id;
    st->show_desktop_active = false;
}

void mw_wm_minimize_window(mw_wm_state *st, int id)
{
    mw_wm_window *win = mw_wm_find(st, id);
    int best_id = -1;
    int best_z = -1;
    int i;

    if (win == NULL)
        return;
    win->minimized = true;
    if (st->active_id == id) {
        for (i = 0; i < MW_WM_MAX_WINDOWS; i++) {
            mw_wm_window *cand = &st->wins[i];
            if (cand->open && !cand->minimized && mw_wm_is_visible(st, cand->id) &&
                cand->z_order > best_z) {
                best_z = cand->z_order;
                best_id = cand->id;
            }
        }
        st->active_id = best_id;
    }
}

void mw_wm_restore_window(mw_wm_state *st, int id)
{
    mw_wm_window *win = mw_wm_find(st, id);

    if (win == NULL)
        return;
    if (win->maximized || win->snap != MW_SNAP_NONE) {
        win->maximized = false;
        win->snap = MW_SNAP_NONE;
        win->x = win->restore_x;
        win->y = win->restore_y;
        win->w = win->restore_w;
        win->h = win->restore_h;
        clamp_rect_to_work(st, &win->x, &win->y, &win->w, &win->h);
    }
    mw_wm_focus_window(st, id);
}

void mw_wm_toggle_maximize(mw_wm_state *st, int id)
{
    mw_wm_window *win = mw_wm_find(st, id);
    int wx, wy, ww, wh;

    if (win == NULL)
        return;
    if (win->maximized) {
        win->maximized = false;
        win->snap = MW_SNAP_NONE;
        win->x = win->restore_x;
        win->y = win->restore_y;
        win->w = win->restore_w;
        win->h = win->restore_h;
        clamp_rect_to_work(st, &win->x, &win->y, &win->w, &win->h);
    } else {
        save_restore_geom(win);
        mw_wm_work_area(st, &wx, &wy, &ww, &wh);
        win->maximized = true;
        win->snap = MW_SNAP_NONE;
        win->x = wx;
        win->y = wy;
        win->w = ww;
        win->h = wh;
    }
    mw_wm_focus_window(st, id);
}

void mw_wm_snap_window(mw_wm_state *st, int id, mw_wm_snap_zone zone)
{
    mw_wm_window *win = mw_wm_find(st, id);
    int wx, wy, ww, wh;
    int half_w, half_h;

    if (win == NULL || !st->snap_enabled)
        return;
    if (zone == MW_SNAP_NONE) {
        mw_wm_restore_window(st, id);
        return;
    }
    save_restore_geom(win);
    mw_wm_work_area(st, &wx, &wy, &ww, &wh);
    half_w = ww / 2;
    half_h = wh / 2;
    win->maximized = false;
    win->snap = zone;

    switch (zone) {
    case MW_SNAP_LEFT:
        win->x = wx;
        win->y = wy;
        win->w = half_w;
        win->h = wh;
        break;
    case MW_SNAP_RIGHT:
        win->x = wx + half_w;
        win->y = wy;
        win->w = ww - half_w;
        win->h = wh;
        break;
    case MW_SNAP_TOP_LEFT:
        win->x = wx;
        win->y = wy;
        win->w = half_w;
        win->h = half_h;
        break;
    case MW_SNAP_TOP_RIGHT:
        win->x = wx + half_w;
        win->y = wy;
        win->w = ww - half_w;
        win->h = half_h;
        break;
    case MW_SNAP_BOTTOM_LEFT:
        win->x = wx;
        win->y = wy + half_h;
        win->w = half_w;
        win->h = wh - half_h;
        break;
    case MW_SNAP_BOTTOM_RIGHT:
        win->x = wx + half_w;
        win->y = wy + half_h;
        win->w = ww - half_w;
        win->h = wh - half_h;
        break;
    default:
        break;
    }
    mw_wm_focus_window(st, id);
}

void mw_wm_move_window(mw_wm_state *st, int id, int x, int y)
{
    mw_wm_window *win = mw_wm_find(st, id);

    if (win == NULL)
        return;
    win->maximized = false;
    win->snap = MW_SNAP_NONE;
    win->x = x;
    win->y = y;
    clamp_rect_to_work(st, &win->x, &win->y, &win->w, &win->h);
    save_restore_geom(win);
}

void mw_wm_resize_window(mw_wm_state *st, int id, int w, int h)
{
    mw_wm_window *win = mw_wm_find(st, id);

    if (win == NULL)
        return;
    win->maximized = false;
    win->snap = MW_SNAP_NONE;
    win->w = w;
    win->h = h;
    clamp_rect_to_work(st, &win->x, &win->y, &win->w, &win->h);
    save_restore_geom(win);
}

void mw_wm_set_always_on_top(mw_wm_state *st, int id, bool enabled)
{
    mw_wm_window *win = mw_wm_find(st, id);

    if (win == NULL)
        return;
    win->always_on_top = enabled;
    if (enabled && win->z_order < 1000)
        win->z_order += 1000;
    else if (!enabled && win->z_order >= 1000)
        win->z_order -= 1000;
}

void mw_wm_set_sticky(mw_wm_state *st, int id, bool enabled)
{
    mw_wm_window *win = mw_wm_find(st, id);

    if (win == NULL)
        return;
    win->sticky = enabled;
}

void mw_wm_switch_workspace(mw_wm_state *st, int ws)
{
    int best_id = -1;
    int best_z = -1;
    int i;

    if (st == NULL || ws < 0 || ws >= st->workspace_count)
        return;
    st->current_workspace = ws;
    st->taskbar_scroll = 0;
    for (i = 0; i < MW_WM_MAX_WINDOWS; i++) {
        mw_wm_window *cand = &st->wins[i];
        if (cand->open && !cand->minimized && mw_wm_is_visible(st, cand->id) &&
            cand->z_order > best_z) {
            best_z = cand->z_order;
            best_id = cand->id;
        }
    }
    st->active_id = best_id;
}

void mw_wm_move_to_workspace(mw_wm_state *st, int id, int ws)
{
    mw_wm_window *win = mw_wm_find(st, id);

    if (win == NULL || ws < 0 || ws >= st->workspace_count)
        return;
    win->sticky = false;
    win->workspace = ws;
    if (ws != st->current_workspace && st->active_id == id)
        st->active_id = -1;
}

bool mw_wm_is_visible(const mw_wm_state *st, int id)
{
    const mw_wm_window *win = mw_wm_find_const(st, id);

    if (win == NULL || !win->open || win->minimized)
        return false;
    return win->sticky || win->workspace == st->current_workspace;
}

void mw_wm_toggle_show_desktop(mw_wm_state *st)
{
    int i;
    bool any_visible = false;

    if (st == NULL)
        return;
    for (i = 0; i < MW_WM_MAX_WINDOWS; i++) {
        if (mw_wm_is_visible(st, st->wins[i].id)) {
            any_visible = true;
            break;
        }
    }
    if (!st->show_desktop_active && any_visible) {
        st->show_desktop_active = true;
        for (i = 0; i < MW_WM_MAX_WINDOWS; i++) {
            mw_wm_window *win = &st->wins[i];
            if (win->open && (win->sticky || win->workspace == st->current_workspace))
                win->minimized = true;
        }
        st->active_id = -1;
    } else {
        st->show_desktop_active = false;
        for (i = 0; i < MW_WM_MAX_WINDOWS; i++) {
            mw_wm_window *win = &st->wins[i];
            if (win->open && (win->sticky || win->workspace == st->current_workspace)) {
                win->minimized = false;
                st->active_id = win->id;
            }
        }
    }
}

int mw_wm_cycle_focus(mw_wm_state *st, bool reverse)
{
    int ids[MW_WM_MAX_WINDOWS];
    int n = 0;
    int cur = -1;
    int i;
    int next_idx;

    if (st == NULL)
        return -1;
    for (i = 0; i < MW_WM_MAX_WINDOWS; i++) {
        mw_wm_window *win = &st->wins[i];
        if (win->open && (win->sticky || win->workspace == st->current_workspace)) {
            if (win->id == st->active_id)
                cur = n;
            ids[n++] = win->id;
        }
    }
    if (n == 0)
        return -1;
    if (cur < 0)
        next_idx = reverse ? (n - 1) : 0;
    else if (reverse)
        next_idx = (cur + n - 1) % n;
    else
        next_idx = (cur + 1) % n;

    mw_wm_focus_window(st, ids[next_idx]);
    return ids[next_idx];
}

int mw_wm_taskbar_scroll(mw_wm_state *st, int delta, int total_visible, int max_slots)
{
    int max_scroll;

    if (st == NULL)
        return 0;
    if (max_slots <= 0 || total_visible <= max_slots) {
        st->taskbar_scroll = 0;
        return 0;
    }
    max_scroll = total_visible - max_slots;
    st->taskbar_scroll += delta;
    if (st->taskbar_scroll < 0)
        st->taskbar_scroll = 0;
    if (st->taskbar_scroll > max_scroll)
        st->taskbar_scroll = max_scroll;
    return st->taskbar_scroll;
}
