/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>

#include "mw/mw_inpututil.h"

static int failures;

static void check(const char *label, int cond)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", label);
        failures++;
    }
}

int main(void)
{
    mw_mouse_state state;
    mw_rect rects[2];
    int count;

    mw_mouse_init(&state, 1280, 720);
    check("init centered", state.x == 640 && state.y == 360);

    /* First dirty rect call emits only the current cursor box. */
    count = mw_mouse_dirty_rects(&state, rects);
    check("initial dirty rect count == 1", count == 1);
    check("initial rect bounds", rects[0].x == 640 - MW_CURSOR_BOX_OFFSET &&
                                 rects[0].y == 360 - MW_CURSOR_BOX_OFFSET &&
                                 rects[0].width == MW_CURSOR_BOX_SIZE &&
                                 rects[0].height == MW_CURSOR_BOX_SIZE);

    /* Moving emits both previous and new cursor boxes. */
    check("apply delta returns true", mw_mouse_apply_delta(&state, 80, 60, 1));
    check("moved coords", state.x == 720 && state.y == 420 && state.buttons == 1);
    count = mw_mouse_dirty_rects(&state, rects);
    check("moved dirty rect count == 2", count == 2);
    check("old rect at 640,360", rects[0].x == 640 - MW_CURSOR_BOX_OFFSET);
    check("new rect at 720,420", rects[1].x == 720 - MW_CURSOR_BOX_OFFSET);

    /* Zero delta with same buttons reports not dirty. */
    check("zero delta not dirty", !mw_mouse_apply_delta(&state, 0, 0, 1));

    /* Clamping at top-left and bottom-right edges. */
    check("clamp top-left", mw_mouse_apply_delta(&state, -5000, -5000, 0));
    check("clamped to 0,0", state.x == 0 && state.y == 0);
    count = mw_mouse_dirty_rects(&state, rects);
    check("edge clipped rect width", count == 2 && rects[1].x == 0 && rects[1].y == 0 &&
                                     rects[1].width == MW_CURSOR_BOX_SIZE - MW_CURSOR_BOX_OFFSET);

    check("clamp bottom-right", mw_mouse_apply_delta(&state, 5000, 5000, 0));
    check("clamped to 1279,719", state.x == 1279 && state.y == 719);

    return failures == 0 ? 0 : 1;
}
