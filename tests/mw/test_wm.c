/* ReUnix project code; not part of original Research Unix V7. */

#include <assert.h>
#include <stdio.h>

#include "mw/mw_wm.h"

int main(void)
{
    mw_wm_state wm;
    const mw_wm_window *w;
    int wx, wy, ww, wh;

    mw_wm_init(&wm, 1280, 720, 38);
    mw_wm_work_area(&wm, &wx, &wy, &ww, &wh);
    assert(wx == 0 && wy == 0 && ww == 1280 && wh == 682);

    /* Top panel changes work area origin. */
    wm.panel_pos = MW_PANEL_TOP;
    mw_wm_work_area(&wm, &wx, &wy, &ww, &wh);
    assert(wx == 0 && wy == 38 && ww == 1280 && wh == 682);
    wm.panel_pos = MW_PANEL_BOTTOM;

    /* Open, focus, z-order. */
    assert(mw_wm_open_window(&wm, 1, 100, 80, 500, 360));
    assert(mw_wm_open_window(&wm, 2, 220, 120, 480, 340));
    assert(wm.active_id == 2);

    /* Maximize + restore. */
    mw_wm_toggle_maximize(&wm, 2);
    w = mw_wm_find_const(&wm, 2);
    assert(w->maximized && w->x == 0 && w->y == 0 && w->w == 1280 && w->h == 682);
    mw_wm_toggle_maximize(&wm, 2);
    assert(!w->maximized && w->x == 220 && w->y == 120 && w->w == 480 && w->h == 340);

    /* Snap left/right & 4 corners. */
    mw_wm_snap_window(&wm, 1, MW_SNAP_LEFT);
    w = mw_wm_find_const(&wm, 1);
    assert(w->x == 0 && w->y == 0 && w->w == 640 && w->h == 682);
    mw_wm_snap_window(&wm, 1, MW_SNAP_BOTTOM_RIGHT);
    assert(w->x == 640 && w->y == 341 && w->w == 640 && w->h == 341);
    mw_wm_restore_window(&wm, 1);
    assert(w->snap == MW_SNAP_NONE && w->x == 100 && w->y == 80);

    /* Move & resize clamping. */
    mw_wm_move_window(&wm, 1, 2000, 2000);
    assert(w->x + w->w <= 1280 && w->y + w->h <= 682);
    mw_wm_resize_window(&wm, 1, 50, 50);
    assert(w->w == MW_WM_MIN_W && w->h == MW_WM_MIN_H);

    /* Always on top. */
    mw_wm_set_always_on_top(&wm, 1, true);
    assert(w->always_on_top && w->z_order >= 1000);

    /* Minimize & restore. */
    mw_wm_minimize_window(&wm, 2);
    assert(mw_wm_find_const(&wm, 2)->minimized);
    assert(!mw_wm_is_visible(&wm, 2));
    mw_wm_restore_window(&wm, 2);
    assert(!mw_wm_find_const(&wm, 2)->minimized && wm.active_id == 2);

    /* Alt+Tab & Alt+Shift+Tab cycling. */
    assert(mw_wm_cycle_focus(&wm, false) == 1);
    assert(wm.active_id == 1);
    assert(mw_wm_cycle_focus(&wm, true) == 2);
    assert(wm.active_id == 2);

    /* Virtual desktops & sticky windows. */
    mw_wm_set_sticky(&wm, 1, true);
    mw_wm_switch_workspace(&wm, 1);
    assert(wm.current_workspace == 1);
    assert(mw_wm_is_visible(&wm, 1));
    assert(!mw_wm_is_visible(&wm, 2));
    mw_wm_move_to_workspace(&wm, 2, 1);
    assert(mw_wm_find_const(&wm, 2)->workspace == 1);

    /* Show desktop toggle. */
    mw_wm_toggle_show_desktop(&wm);
    assert(wm.show_desktop_active && !mw_wm_is_visible(&wm, 1));
    mw_wm_toggle_show_desktop(&wm);
    assert(!wm.show_desktop_active && mw_wm_is_visible(&wm, 1));

    /* Taskbar overflow scroll. */
    assert(mw_wm_taskbar_scroll(&wm, 2, 8, 5) == 2);
    assert(mw_wm_taskbar_scroll(&wm, 5, 8, 5) == 3);
    assert(mw_wm_taskbar_scroll(&wm, -10, 8, 5) == 0);

    mw_wm_close_window(&wm, 1);
    mw_wm_close_window(&wm, 2);
    assert(wm.active_id == -1);

    printf("mw_wm_tests: ok\n");
    return 0;
}
