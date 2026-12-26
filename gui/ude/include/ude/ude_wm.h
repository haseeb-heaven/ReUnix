/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_WM_H
#define UDE_WM_H

#include <stdbool.h>
#include <stdint.h>

#include "ude/ude_event.h"
#include "ude/ude_fb.h"
#include "ude/ude_theme.h"
#include "ude/ude_types.h"

#define UDE_MAX_WINDOWS 16
#define UDE_MAX_WORKSPACES 6
#define UDE_WM_MAX_RULES 8
#define UDE_WINDOW_TITLE_CAPACITY 64
#define UDE_WINDOW_MINIMUM_WIDTH 160
#define UDE_WINDOW_MINIMUM_HEIGHT 80

typedef struct ude_window ude_window;
typedef struct ude_window_manager ude_window_manager;

typedef enum ude_window_kind {
    UDE_WINDOW_KIND_GENERIC = 0,
    UDE_WINDOW_KIND_TERMINAL,
    UDE_WINDOW_KIND_FILE_MANAGER,
    UDE_WINDOW_KIND_SETTINGS,
    UDE_WINDOW_KIND_SYSTEM_INFORMATION,
    UDE_WINDOW_KIND_EDITOR,
    UDE_WINDOW_KIND_DEVICES
} ude_window_kind;

typedef enum ude_window_state {
    UDE_WINDOW_STATE_NORMAL = 0,
    UDE_WINDOW_STATE_MINIMIZED,
    UDE_WINDOW_STATE_MAXIMIZED,
    UDE_WINDOW_STATE_FULLSCREEN
} ude_window_state;

typedef enum ude_wm_snap_zone {
    UDE_WM_SNAP_NONE = 0,
    UDE_WM_SNAP_LEFT,
    UDE_WM_SNAP_RIGHT,
    UDE_WM_SNAP_TOP,
    UDE_WM_SNAP_BOTTOM,
    UDE_WM_SNAP_TOP_LEFT,
    UDE_WM_SNAP_TOP_RIGHT,
    UDE_WM_SNAP_BOTTOM_LEFT,
    UDE_WM_SNAP_BOTTOM_RIGHT
} ude_wm_snap_zone;

typedef struct ude_wm_rule {
    bool in_use;
    char title_contains[UDE_WINDOW_TITLE_CAPACITY];
    int kind;
    int workspace;
    bool always_on_top;
    bool maximize;
} ude_wm_rule;

typedef void (*ude_window_draw_function)(ude_window *window, ude_framebuffer *framebuffer,
                                         ude_rect content_area, void *context);
typedef bool (*ude_window_event_function)(ude_window *window, const ude_event *event,
                                          void *context);
typedef bool (*ude_window_tick_function)(ude_window *window, uint64_t now_ms, void *context);
typedef void (*ude_window_close_function)(ude_window *window, void *context);

struct ude_window {
    bool in_use;
    int identifier;
    char title[UDE_WINDOW_TITLE_CAPACITY];
    ude_rect frame;
    ude_rect restore_frame;
    ude_window_state state;
    ude_window_kind kind;
    bool resizable;
    bool closable;
    bool minimizable;
    bool maximizable;
    int workspace;
    bool workspace_hidden;
    ude_window_state hidden_state;
    bool sticky;
    bool always_on_top;
    int snap_zone;
    void *application_data;
    void *application_context;
    ude_window_draw_function draw;
    ude_window_event_function handle_event;
    ude_window_close_function close;
    ude_window_tick_function tick;
    ude_window_manager *manager;
};

typedef enum ude_wm_drag_mode {
    UDE_WM_DRAG_NONE = 0,
    UDE_WM_DRAG_MOVE,
    UDE_WM_DRAG_RESIZE
} ude_wm_drag_mode;

typedef enum ude_wm_hit_region {
    UDE_WM_HIT_NONE = 0,
    UDE_WM_HIT_CONTENT,
    UDE_WM_HIT_TITLE,
    UDE_WM_HIT_CLOSE_BUTTON,
    UDE_WM_HIT_MINIMIZE_BUTTON,
    UDE_WM_HIT_MAXIMIZE_BUTTON,
    UDE_WM_HIT_RESIZE_CORNER
} ude_wm_hit_region;

typedef struct ude_wm_hit {
    ude_window *window;
    ude_wm_hit_region region;
} ude_wm_hit;

struct ude_window_manager {
    ude_window windows[UDE_MAX_WINDOWS];
    int stack[UDE_MAX_WINDOWS];
    int stack_count;
    int active_index;
    int next_identifier;
    ude_rect work_area;
    const ude_theme *theme;
    ude_wm_drag_mode drag_mode;
    int drag_window_index;
    int drag_offset_x;
    int drag_offset_y;
    ude_rect drag_start_frame;
    int drag_start_pointer_x;
    int drag_start_pointer_y;
    int workspace_count;
    int current_workspace;
    bool show_desktop;
    int show_desktop_slots[UDE_MAX_WINDOWS];
    ude_window_state show_desktop_states[UDE_MAX_WINDOWS];
    int show_desktop_count;
    ude_wm_rule rules[UDE_WM_MAX_RULES];
};

void ude_wm_init(ude_window_manager *manager, ude_rect work_area, const ude_theme *theme);

ude_window *ude_wm_create_window(ude_window_manager *manager, const char *title, ude_rect frame,
                                 ude_window_kind kind);
bool ude_wm_destroy_window(ude_window_manager *manager, ude_window *window);
bool ude_wm_close_window(ude_window_manager *manager, ude_window *window);
ude_window *ude_wm_active_window(ude_window_manager *manager);
ude_window *ude_wm_window_by_identifier(ude_window_manager *manager, int identifier);
ude_window *ude_wm_window_by_title(ude_window_manager *manager, const char *title);
int ude_wm_visible_window_count(ude_window_manager *manager);
ude_window *ude_wm_visible_window_at(ude_window_manager *manager, int stack_position);

void ude_wm_focus_window(ude_window_manager *manager, ude_window *window);
void ude_wm_raise_window(ude_window_manager *manager, ude_window *window);
void ude_wm_move_window(ude_window_manager *manager, ude_window *window, int x, int y);
void ude_wm_resize_window(ude_window_manager *manager, ude_window *window, int width, int height);
bool ude_wm_minimize_window(ude_window_manager *manager, ude_window *window);
bool ude_wm_maximize_window(ude_window_manager *manager, ude_window *window);
bool ude_wm_restore_window(ude_window_manager *manager, ude_window *window);

ude_wm_hit ude_wm_hit_test(ude_window_manager *manager, int x, int y);
ude_rect ude_wm_window_content_area(const ude_window *window);
ude_rect ude_wm_window_title_area(const ude_window *window);
ude_rect ude_wm_close_button_area(const ude_window *window);
ude_rect ude_wm_minimize_button_area(const ude_window *window);
ude_rect ude_wm_maximize_button_area(const ude_window *window);

bool ude_wm_pointer_press(ude_window_manager *manager, int x, int y, uint8_t button);
void ude_wm_pointer_move(ude_window_manager *manager, int x, int y);
void ude_wm_pointer_release(ude_window_manager *manager);

bool ude_wm_set_workspace_count(ude_window_manager *manager, int count);
bool ude_wm_switch_workspace(ude_window_manager *manager, int index);
bool ude_wm_move_window_to_workspace(ude_window_manager *manager, ude_window *window,
                                     int workspace);
bool ude_wm_window_on_current_workspace(const ude_window_manager *manager,
                                        const ude_window *window);
void ude_wm_set_sticky(ude_window_manager *manager, ude_window *window, bool sticky);
bool ude_wm_snap_window(ude_window_manager *manager, ude_window *window, ude_wm_snap_zone zone);
bool ude_wm_toggle_fullscreen(ude_window_manager *manager, ude_window *window);
bool ude_wm_toggle_show_desktop(ude_window_manager *manager);
ude_window *ude_wm_focus_next(ude_window_manager *manager);
ude_window *ude_wm_focus_previous(ude_window_manager *manager);
bool ude_wm_add_rule(ude_window_manager *manager, const ude_wm_rule *rule);
void ude_wm_clear_rules(ude_window_manager *manager);

#endif
