/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_INPUTUTIL_H
#define MW_INPUTUTIL_H

#include <stdbool.h>

#define MW_CURSOR_BOX_OFFSET 16
#define MW_CURSOR_BOX_SIZE 44

typedef struct mw_rect {
    int x;
    int y;
    int width;
    int height;
} mw_rect;

typedef struct mw_mouse_state {
    int x;
    int y;
    int prev_x;
    int prev_y;
    int width;
    int height;
    int buttons;
    bool has_prev;
} mw_mouse_state;

void mw_mouse_init(mw_mouse_state *state, int width, int height);
bool mw_mouse_apply_delta(mw_mouse_state *state, int dx, int dy, int buttons);
int mw_mouse_dirty_rects(mw_mouse_state *state, mw_rect rects[2]);

#endif
