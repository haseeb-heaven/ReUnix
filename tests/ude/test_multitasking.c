/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_wm.h"
#include "test_harness.h"

void ude_test_multitasking(void)
{
    ude_window_manager wm;
    ude_window *w1;
    ude_window *w2;
    ude_window *w_sticky;
    ude_rect work = ude_rect_make(0, 28, 1280, 656);

    ude_wm_init(&wm, work, ude_theme_dark());
    UDE_CHECK_EQUAL_INT(4, wm.workspace_count);
    UDE_CHECK_EQUAL_INT(0, wm.current_workspace);

    /* Create windows on workspace 0 */
    w1 = ude_wm_create_window(&wm, "W1", ude_rect_make(40, 60, 300, 200), UDE_WINDOW_KIND_GENERIC);
    w2 = ude_wm_create_window(&wm, "W2", ude_rect_make(120, 80, 300, 200), UDE_WINDOW_KIND_GENERIC);
    w_sticky = ude_wm_create_window(&wm, "Sticky", ude_rect_make(200, 100, 220, 160),
                                    UDE_WINDOW_KIND_GENERIC);
    UDE_CHECK(w1 != NULL && w2 != NULL && w_sticky != NULL);
    ude_wm_set_sticky(&wm, w_sticky, true);

    /* Move w2 to workspace 1; verify it hides on workspace 0 and appears on workspace 1 */
    UDE_CHECK(ude_wm_move_window_to_workspace(&wm, w2, 1));
    UDE_CHECK(!ude_wm_window_on_current_workspace(&wm, w2));
    UDE_CHECK(ude_wm_window_on_current_workspace(&wm, w1));
    UDE_CHECK(ude_wm_window_on_current_workspace(&wm, w_sticky));

    /* Switch to workspace 1 (populated) */
    UDE_CHECK(ude_wm_switch_workspace(&wm, 1));
    UDE_CHECK(ude_wm_window_on_current_workspace(&wm, w2));
    UDE_CHECK(!ude_wm_window_on_current_workspace(&wm, w1));
    UDE_CHECK(ude_wm_window_on_current_workspace(&wm, w_sticky));

    /* Switch to empty workspace 2 */
    UDE_CHECK(ude_wm_switch_workspace(&wm, 2));
    UDE_CHECK(!ude_wm_window_on_current_workspace(&wm, w1));
    UDE_CHECK(!ude_wm_window_on_current_workspace(&wm, w2));
    UDE_CHECK(ude_wm_window_on_current_workspace(&wm, w_sticky));

    /* Shrink workspace count from 4 to 2: w2 on ws 1 stays, move a window on ws 3 -> 1 */
    UDE_CHECK(ude_wm_switch_workspace(&wm, 3));
    ude_window *w3 = ude_wm_create_window(&wm, "W3", ude_rect_make(50, 50, 200, 180),
                                          UDE_WINDOW_KIND_GENERIC);
    UDE_CHECK(w3 != NULL);
    UDE_CHECK(ude_wm_set_workspace_count(&wm, 2));
    UDE_CHECK_EQUAL_INT(1, wm.current_workspace);
    UDE_CHECK_EQUAL_INT(1, w3->workspace);
    UDE_CHECK(ude_wm_window_on_current_workspace(&wm, w3));

    /* Alt+Tab focus cycling */
    ude_wm_focus_window(&wm, w2);
    UDE_CHECK(ude_wm_focus_next(&wm) != NULL);
    UDE_CHECK(ude_wm_focus_previous(&wm) != NULL);

    /* Snapping & tiling */
    UDE_CHECK(ude_wm_snap_window(&wm, w2, UDE_WM_SNAP_LEFT));
    UDE_CHECK_EQUAL_INT(work.x, w2->frame.x);
    UDE_CHECK_EQUAL_INT(work.width / 2, w2->frame.width);
    UDE_CHECK(ude_wm_snap_window(&wm, w2, UDE_WM_SNAP_TOP_RIGHT));
    UDE_CHECK_EQUAL_INT(work.height / 2, w2->frame.height);

    /* Fullscreen & Show Desktop */
    UDE_CHECK(ude_wm_toggle_fullscreen(&wm, w2));
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_STATE_FULLSCREEN, w2->state);
    UDE_CHECK(ude_wm_toggle_fullscreen(&wm, w2));
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_STATE_NORMAL, w2->state);

    UDE_CHECK(ude_wm_toggle_show_desktop(&wm));
    UDE_CHECK(wm.show_desktop);
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_STATE_MINIMIZED, w2->state);
    UDE_CHECK(ude_wm_toggle_show_desktop(&wm));
    UDE_CHECK(!wm.show_desktop);
}
