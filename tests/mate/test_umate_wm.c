/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include <assert.h>
#include <stdio.h>

#include "umate/umate_wm.h"

int main(void)
{
    umate_wm wm;
    umate_hit_zone zone;

    umate_wm_init(&wm, 1280, 720);
    umate_wm_open(&wm, 0, "UFiles", 100, 80, 600, 400);
    umate_wm_open(&wm, 1, "UTerminal", 180, 120, 600, 400);
    assert(wm.active_id == 1);
    assert(umate_wm_top_at(&wm, 200, 150, &zone) == 1);
    assert(zone == UMATE_HIT_CLIENT);

    /* Titlebar drag moves window 1 cleanly inside panel bounds */
    assert(umate_wm_top_at(&wm, 220, 130, &zone) == 1);
    assert(zone == UMATE_HIT_TITLEBAR);
    umate_wm_begin_drag(&wm, 1, 220, 130);
    umate_wm_drag_to(&wm, 320, 200);
    umate_wm_end_drag(&wm);
    assert(wm.windows[1].x == 280 && wm.windows[1].y == 190);

    /* Maximize & restore */
    umate_wm_toggle_max(&wm, 1);
    assert(wm.windows[1].maximized && wm.windows[1].w == 1280);
    umate_wm_toggle_max(&wm, 1);
    assert(!wm.windows[1].maximized && wm.windows[1].w == 600);

    /* Workspaces */
    umate_wm_switch_ws(&wm, 1);
    assert(!umate_wm_is_visible(&wm, 1));
    umate_wm_switch_ws(&wm, 0);
    assert(umate_wm_is_visible(&wm, 1));

    printf("umate-wm tests passed\n");
    return 0;
}
