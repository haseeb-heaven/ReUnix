/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_INPUTUTIL_H
#define MW_INPUTUTIL_H

#include <stdbool.h>
#include <stdint.h>

#define MW_CURSOR_BOX_OFFSET 16
#define MW_CURSOR_BOX_SIZE 44
#define MW_DBLCLICK_MS 500U
#define MW_DBLCLICK_DIST 8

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

typedef struct mw_click_tracker {
    int last_id;
    int last_x;
    int last_y;
    uint32_t last_time_ms;
    bool has_last;
} mw_click_tracker;

void mw_mouse_init(mw_mouse_state *state, int width, int height);
bool mw_mouse_apply_delta(mw_mouse_state *state, int dx, int dy, int buttons);
int mw_mouse_dirty_rects(mw_mouse_state *state, mw_rect rects[2]);
void mw_popup_clamp(int req_x, int req_y, int pop_w, int pop_h,
                    int area_w, int area_h, int *out_x, int *out_y);

void mw_click_reset(mw_click_tracker *tr);
bool mw_click_is_double(mw_click_tracker *tr, int item_id, int x, int y, uint32_t now_ms);
bool mw_rects_intersect(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh);

#endif
