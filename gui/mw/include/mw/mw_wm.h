/* ReUnix project code; not part of original Research Unix V7. */
#ifndef MW_WM_H
#define MW_WM_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MW_WM_MAX_WINDOWS 16
#define MW_WM_MAX_WORKSPACES 4
#define MW_WM_MIN_W 240
#define MW_WM_MIN_H 160

typedef enum mw_wm_snap_zone {
    MW_SNAP_NONE = 0,
    MW_SNAP_LEFT,
    MW_SNAP_RIGHT,
    MW_SNAP_TOP_LEFT,
    MW_SNAP_TOP_RIGHT,
    MW_SNAP_BOTTOM_LEFT,
    MW_SNAP_BOTTOM_RIGHT
} mw_wm_snap_zone;

typedef enum mw_panel_pos {
    MW_PANEL_BOTTOM = 0,
    MW_PANEL_TOP = 1
} mw_panel_pos;

typedef struct mw_wm_window {
    int id;
    bool open;
    bool minimized;
    bool maximized;
    bool always_on_top;
    bool sticky;
    int workspace;
    mw_wm_snap_zone snap;
    int x;
    int y;
    int w;
    int h;
    int restore_x;
    int restore_y;
    int restore_w;
    int restore_h;
    int z_order;
} mw_wm_window;

typedef struct mw_wm_state {
    mw_wm_window wins[MW_WM_MAX_WINDOWS];
    int active_id;
    int current_workspace;
    int workspace_count;
    int screen_w;
    int screen_h;
    int panel_h;
    mw_panel_pos panel_pos;
    bool snap_enabled;
    bool show_desktop_active;
    int taskbar_scroll;
    int next_z;
} mw_wm_state;

void mw_wm_init(mw_wm_state *st, int screen_w, int screen_h, int panel_h);
void mw_wm_work_area(const mw_wm_state *st, int *wx, int *wy, int *ww, int *wh);

mw_wm_window *mw_wm_find(mw_wm_state *st, int id);
const mw_wm_window *mw_wm_find_const(const mw_wm_state *st, int id);

bool mw_wm_open_window(mw_wm_state *st, int id, int x, int y, int w, int h);
void mw_wm_close_window(mw_wm_state *st, int id);

void mw_wm_focus_window(mw_wm_state *st, int id);
void mw_wm_minimize_window(mw_wm_state *st, int id);
void mw_wm_restore_window(mw_wm_state *st, int id);
void mw_wm_toggle_maximize(mw_wm_state *st, int id);
void mw_wm_snap_window(mw_wm_state *st, int id, mw_wm_snap_zone zone);
void mw_wm_move_window(mw_wm_state *st, int id, int x, int y);
void mw_wm_resize_window(mw_wm_state *st, int id, int w, int h);

void mw_wm_set_always_on_top(mw_wm_state *st, int id, bool enabled);
void mw_wm_set_sticky(mw_wm_state *st, int id, bool enabled);

void mw_wm_switch_workspace(mw_wm_state *st, int ws);
void mw_wm_move_to_workspace(mw_wm_state *st, int id, int ws);
bool mw_wm_is_visible(const mw_wm_state *st, int id);

void mw_wm_toggle_show_desktop(mw_wm_state *st);
int mw_wm_cycle_focus(mw_wm_state *st, bool reverse);
int mw_wm_taskbar_scroll(mw_wm_state *st, int delta, int total_visible, int max_slots);

#ifdef __cplusplus
}
#endif

#endif
