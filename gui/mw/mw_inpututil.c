/* ReUnix project code; not part of original Research Unix V7.
 *
 * Pure-C11 mouse coordinate clamping and cursor dirty-rectangle tracking
 * shared between the V7 host adapter and host unit tests.
 */

#include <stddef.h>

#include "mw/mw_inpututil.h"

static int clamp_coord(int value, int low, int high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

static void clip_cursor_rect(int cx, int cy, int screen_w, int screen_h, mw_rect *out)
{
    int x0 = cx - MW_CURSOR_BOX_OFFSET;
    int y0 = cy - MW_CURSOR_BOX_OFFSET;
    int x1 = x0 + MW_CURSOR_BOX_SIZE;
    int y1 = y0 + MW_CURSOR_BOX_SIZE;

    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 > screen_w)
        x1 = screen_w;
    if (y1 > screen_h)
        y1 = screen_h;
    out->x = x0;
    out->y = y0;
    out->width = x1 > x0 ? x1 - x0 : 0;
    out->height = y1 > y0 ? y1 - y0 : 0;
}

void mw_mouse_init(mw_mouse_state *state, int width, int height)
{
    if (state == NULL)
        return;
    state->width = width > 0 ? width : 1;
    state->height = height > 0 ? height : 1;
    state->x = state->width / 2;
    state->y = state->height / 2;
    state->prev_x = state->x;
    state->prev_y = state->y;
    state->buttons = 0;
    state->has_prev = false;
}

bool mw_mouse_apply_delta(mw_mouse_state *state, int dx, int dy, int buttons)
{
    int nx;
    int ny;
    bool moved;

    if (state == NULL)
        return false;
    nx = clamp_coord(state->x + dx, 0, state->width - 1);
    ny = clamp_coord(state->y + dy, 0, state->height - 1);
    moved = (nx != state->x || ny != state->y || buttons != state->buttons);
    state->x = nx;
    state->y = ny;
    state->buttons = buttons;
    return moved;
}

int mw_mouse_dirty_rects(mw_mouse_state *state, mw_rect rects[2])
{
    int count = 0;

    if (state == NULL || rects == NULL)
        return 0;
    if (state->has_prev && (state->prev_x != state->x || state->prev_y != state->y)) {
        clip_cursor_rect(state->prev_x, state->prev_y, state->width, state->height, &rects[count]);
        if (rects[count].width > 0 && rects[count].height > 0)
            count++;
    }
    clip_cursor_rect(state->x, state->y, state->width, state->height, &rects[count]);
    if (rects[count].width > 0 && rects[count].height > 0)
        count++;
    state->prev_x = state->x;
    state->prev_y = state->y;
    state->has_prev = true;
    return count;
}
