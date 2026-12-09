/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef UMATE_WM_H
#define UMATE_WM_H

#include <stdbool.h>

#define UMATE_MAX_WINDOWS 16
#define UMATE_TITLEBAR_H 24
#define UMATE_TOP_PANEL_H 28
#define UMATE_BOT_PANEL_H 28

typedef enum umate_hit_zone {
    UMATE_HIT_NONE = 0,
    UMATE_HIT_CLIENT = 1,
    UMATE_HIT_TITLEBAR = 2,
    UMATE_HIT_BTN_MIN = 3,
    UMATE_HIT_BTN_MAX = 4,
    UMATE_HIT_BTN_CLOSE = 5
} umate_hit_zone;

typedef struct umate_window {
    int id;
    const char *title;
    int x;
    int y;
    int w;
    int h;
    int save_x;
    int save_y;
    int save_w;
    int save_h;
    bool open;
    bool minimized;
    bool maximized;
    int workspace;
    void *user_data;
} umate_window;

typedef struct umate_wm {
    umate_window windows[UMATE_MAX_WINDOWS];
    int z_order[UMATE_MAX_WINDOWS];
    int z_count;
    int active_id;
    int workspace;
    int workspace_count;
    bool show_desktop;
    int screen_w;
    int screen_h;
    int drag_id;
    int drag_off_x;
    int drag_off_y;
} umate_wm;

void umate_wm_init(umate_wm *wm, int screen_w, int screen_h);
void umate_wm_open(umate_wm *wm, int id, const char *title, int x, int y, int w, int h);
void umate_wm_close(umate_wm *wm, int id);
void umate_wm_focus(umate_wm *wm, int id);
void umate_wm_minimize(umate_wm *wm, int id);
void umate_wm_toggle_max(umate_wm *wm, int id);
void umate_wm_switch_ws(umate_wm *wm, int ws);
void umate_wm_toggle_show_desktop(umate_wm *wm);
void umate_wm_begin_drag(umate_wm *wm, int id, int mx, int my);
void umate_wm_drag_to(umate_wm *wm, int mx, int my);
void umate_wm_end_drag(umate_wm *wm);
int umate_wm_top_at(const umate_wm *wm, int mx, int my, umate_hit_zone *out_zone);
bool umate_wm_is_visible(const umate_wm *wm, int id);

#endif
