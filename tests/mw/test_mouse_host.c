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

    {
        int px = -1;
        int py = -1;

        mw_popup_clamp(540, 260, 216, 268, 1280, 682, &px, &py);
        check("popup normal", px == 540 && py == 260);

        mw_popup_clamp(1200, 600, 216, 268, 1280, 682, &px, &py);
        check("popup clamped bottom-right", px == 1064 && py == 414);

        mw_popup_clamp(-20, -10, 216, 268, 1280, 682, &px, &py);
        check("popup clamped negative", px == 0 && py == 0);
    }

    {
        mw_click_tracker tr;

        mw_click_reset(&tr);
        check("first click selects only", !mw_click_is_double(&tr, 1, 60, 60, 1000));
        check("second fast click launches", mw_click_is_double(&tr, 1, 64, 62, 1250));
        check("third click after launch is single", !mw_click_is_double(&tr, 1, 64, 62, 1300));
        check("slow second click >500ms does not launch",
              !mw_click_is_double(&tr, 1, 64, 62, 2000));
        check("moved >8px does not launch",
              !mw_click_is_double(&tr, 1, 80, 62, 2100));
        check("different item does not launch",
              !mw_click_is_double(&tr, 2, 80, 62, 2150));
    }

    check("rects intersect overlap", mw_rects_intersect(10, 10, 50, 50, 40, 40, 50, 50));
    check("rects intersect disjoint", !mw_rects_intersect(10, 10, 20, 20, 40, 40, 20, 20));
    check("rects intersect zero size", !mw_rects_intersect(10, 10, 0, 20, 10, 10, 20, 20));

    return failures == 0 ? 0 : 1;
}
