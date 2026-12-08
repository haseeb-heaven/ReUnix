/* ReUnix project code; not part of original Research Unix V7. */

#ifndef UDE_DESKTOP_H
#define UDE_DESKTOP_H

#include <stdbool.h>
#include <stdint.h>

#include "ude/ude_compositor.h"
#include "ude/ude_event.h"
#include "ude/ude_fb.h"
#include "ude/ude_theme.h"
#include "ude/ude_wm.h"

#define UDE_DESKTOP_MAX_ICONS 8
#define UDE_DESKTOP_ICON_LABEL_CAPACITY 32
#define UDE_DESKTOP_TOP_PANEL_HEIGHT 28
#define UDE_DESKTOP_TASKBAR_HEIGHT 36

typedef enum ude_desktop_action {
    UDE_DESKTOP_ACTION_NONE = 0,
    UDE_DESKTOP_ACTION_LAUNCH_TERMINAL,
    UDE_DESKTOP_ACTION_LAUNCH_FILE_MANAGER,
    UDE_DESKTOP_ACTION_LAUNCH_TEXT_EDITOR,
    UDE_DESKTOP_ACTION_OPEN_SETTINGS,
    UDE_DESKTOP_ACTION_OPEN_SYSTEM_INFO,
    UDE_DESKTOP_ACTION_TOGGLE_THEME,
    UDE_DESKTOP_ACTION_EXIT
} ude_desktop_action;

typedef struct ude_desktop_icon {
    char label[UDE_DESKTOP_ICON_LABEL_CAPACITY];
    ude_rect bounds;
    ude_desktop_action action;
    ude_color badge_color;
    const char *badge_glyph;
    bool selected;
} ude_desktop_icon;

typedef struct ude_desktop {
    ude_framebuffer *framebuffer;
    ude_window_manager window_manager;
    ude_compositor compositor;
    const ude_theme *theme;
    ude_desktop_icon icons[UDE_DESKTOP_MAX_ICONS];
    int icon_count;
    int dragging_icon_index;
    int icon_drag_offset_x;
    int icon_drag_offset_y;
    int last_clicked_icon_index;
    uint64_t last_icon_click_ms;
    int open_menu_index;
    int pointer_x;
    int pointer_y;
    bool pointer_pressed;
    bool exit_requested;
    char working_directory[256];
    char clock_text[16];
    uint64_t last_clock_update_ms;
    bool login_active;
    bool login_create_mode;
    int login_active_field;
    char login_username[32];
    char login_password[32];
    char saved_username[32];
    char saved_password[32];
    char active_username[32];
    char login_error[64];
    bool credentials_changed;
} ude_desktop;

void ude_desktop_init(ude_desktop *desktop, ude_framebuffer *framebuffer,
                      const char *working_directory);
void ude_desktop_begin_login(ude_desktop *desktop, bool create_mode,
                             const char *saved_username, const char *saved_password);
void ude_desktop_set_theme(ude_desktop *desktop, const ude_theme *theme);
bool ude_desktop_handle_event(ude_desktop *desktop, const ude_event *event);
void ude_desktop_tick(ude_desktop *desktop);
void ude_desktop_render(ude_desktop *desktop);
bool ude_desktop_execute_action(ude_desktop *desktop, ude_desktop_action action);

#endif
