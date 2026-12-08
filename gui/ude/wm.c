/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_wm.h"

#include <string.h>

static int ude_wm_slot_index(ude_window_manager *manager, const ude_window *window)
{
    if (manager == NULL || window == NULL)
        return -1;

    if (window < &manager->windows[0] || window >= &manager->windows[UDE_MAX_WINDOWS])
        return -1;

    return (int)(window - &manager->windows[0]);
}

static void ude_wm_copy_title(char *destination, const char *source)
{
    size_t index = 0;

    if (destination == NULL)
        return;

    if (source != NULL) {
        while (source[index] != '\0' && index + 1 < UDE_WINDOW_TITLE_CAPACITY) {
            destination[index] = source[index];
            index++;
        }
    }

    destination[index] = '\0';
}

static void ude_wm_stack_remove(ude_window_manager *manager, int window_index)
{
    int position = 0;

    while (position < manager->stack_count) {
        if (manager->stack[position] == window_index) {
            for (int index = position; index + 1 < manager->stack_count; index++)
                manager->stack[index] = manager->stack[index + 1];
            manager->stack_count--;
            return;
        }
        position++;
    }
}

static void ude_wm_stack_append(ude_window_manager *manager, int window_index)
{
    ude_wm_stack_remove(manager, window_index);

    if (manager->stack_count < UDE_MAX_WINDOWS)
        manager->stack[manager->stack_count++] = window_index;
}

static int ude_wm_nearest_free_slot(ude_window_manager *manager)
{
    for (int index = 0; index < UDE_MAX_WINDOWS; index++) {
        if (!manager->windows[index].in_use)
            return index;
    }

    return -1;
}

static bool ude_wm_title_matches(const char *title, const char *needle)
{
    size_t needle_length;

    if (needle == NULL || needle[0] == '\0')
        return true;
    needle_length = strlen(needle);
    if (title == NULL || strlen(title) < needle_length)
        return false;

    for (size_t start = 0; title[start] != '\0'; start++) {
        size_t index = 0;
        while (index < needle_length && title[start + index] != '\0') {
            char left = title[start + index];
            char right = needle[index];
            if (left >= 'A' && left <= 'Z')
                left = (char)(left - 'A' + 'a');
            if (right >= 'A' && right <= 'Z')
                right = (char)(right - 'A' + 'a');
            if (left != right)
                break;
            index++;
        }
        if (index == needle_length)
            return true;
    }
    return false;
}

static int ude_wm_clamp(int value, int minimum, int maximum)
{
    if (value < minimum)
        return minimum;
    if (value > maximum)
        return maximum;
    return value;
}

static void ude_wm_clamp_frame_to_work_area(ude_window_manager *manager, ude_rect *frame,
                                            bool moving)
{
    ude_rect work_area = manager->work_area;
    int visible_width = 80;
    int maximum_x;
    int maximum_y;

    if (frame->width > work_area.width)
        frame->width = work_area.width;
    if (frame->height > work_area.height)
        frame->height = work_area.height;

    maximum_x = work_area.x + work_area.width - visible_width;
    maximum_y = work_area.y + work_area.height - manager->theme->title_height;

    if (moving) {
        frame->x = ude_wm_clamp(frame->x, work_area.x - frame->width + visible_width, maximum_x);
        frame->y = ude_wm_clamp(frame->y, work_area.y, maximum_y);
        return;
    }

    frame->x = ude_wm_clamp(frame->x, work_area.x, work_area.x + work_area.width - frame->width);
    frame->y = ude_wm_clamp(frame->y, work_area.y, work_area.y + work_area.height - frame->height);
}

void ude_wm_init(ude_window_manager *manager, ude_rect work_area, const ude_theme *theme)
{
    if (manager == NULL)
        return;

    memset(manager, 0, sizeof(*manager));
    manager->work_area = work_area;
    manager->theme = theme != NULL ? theme : ude_theme_dark();
    manager->active_index = -1;
    manager->next_identifier = 1;
    manager->drag_window_index = -1;
    manager->workspace_count = 4;
    manager->current_workspace = 0;
    manager->show_desktop = false;
}

ude_window *ude_wm_create_window(ude_window_manager *manager, const char *title, ude_rect frame,
                                 ude_window_kind kind)
{
    int slot_index;
    ude_window *window;

    if (manager == NULL || ude_rect_is_empty(manager->work_area))
        return NULL;

    slot_index = ude_wm_nearest_free_slot(manager);
    if (slot_index < 0)
        return NULL;

    if (frame.width < UDE_WINDOW_MINIMUM_WIDTH)
        frame.width = UDE_WINDOW_MINIMUM_WIDTH;
    if (frame.height < UDE_WINDOW_MINIMUM_HEIGHT)
        frame.height = UDE_WINDOW_MINIMUM_HEIGHT;

    if (frame.x == 0 && frame.y == 0) {
        int cascade_offset = manager->stack_count * 24;

        frame.x = manager->work_area.x + 48 + cascade_offset;
        frame.y = manager->work_area.y + 36 + cascade_offset;
    }

    window = &manager->windows[slot_index];
    memset(window, 0, sizeof(*window));
    window->in_use = true;
    window->identifier = manager->next_identifier++;
    window->frame = frame;
    window->restore_frame = frame;
    window->state = UDE_WINDOW_STATE_NORMAL;
    window->kind = kind;
    window->resizable = true;
    window->closable = true;
    window->minimizable = true;
    window->maximizable = true;
    window->manager = manager;
    window->workspace = manager->current_workspace;
    ude_wm_copy_title(window->title, title);

    for (int rule_index = 0; rule_index < UDE_WM_MAX_RULES; rule_index++) {
        ude_wm_rule *rule = &manager->rules[rule_index];
        if (!rule->in_use)
            continue;
        if (rule->kind >= 0 && rule->kind != (int)kind)
            continue;
        if (!ude_wm_title_matches(window->title, rule->title_contains))
            continue;
        if (rule->workspace >= 0 && rule->workspace < manager->workspace_count)
            window->workspace = rule->workspace;
        window->always_on_top = rule->always_on_top;
        if (rule->maximize)
            window->state = UDE_WINDOW_STATE_MAXIMIZED;
        break;
    }

    ude_wm_clamp_frame_to_work_area(manager, &window->frame, false);
    window->restore_frame = window->frame;
    if (window->state == UDE_WINDOW_STATE_MAXIMIZED) {
        window->restore_frame = window->frame;
        window->frame = manager->work_area;
    }

    if (window->workspace == manager->current_workspace) {
        ude_wm_stack_append(manager, slot_index);
        manager->active_index = slot_index;
    } else {
        window->workspace_hidden = true;
        window->hidden_state = window->state;
        window->state = UDE_WINDOW_STATE_MINIMIZED;
    }
    return window;
}

bool ude_wm_destroy_window(ude_window_manager *manager, ude_window *window)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use)
        return false;

    ude_wm_stack_remove(manager, slot_index);

    if (manager->active_index == slot_index)
        manager->active_index = manager->stack_count > 0 ? manager->stack[manager->stack_count - 1]
                                                         : -1;

    if (manager->drag_window_index == slot_index) {
        manager->drag_mode = UDE_WM_DRAG_NONE;
        manager->drag_window_index = -1;
    }

    memset(window, 0, sizeof(*window));
    return true;
}

bool ude_wm_close_window(ude_window_manager *manager, ude_window *window)
{
    if (manager == NULL || window == NULL || !window->in_use)
        return false;

    if (window->close != NULL)
        window->close(window, window->application_context);

    return ude_wm_destroy_window(manager, window);
}

ude_window *ude_wm_active_window(ude_window_manager *manager)
{
    if (manager == NULL || manager->active_index < 0 ||
        manager->active_index >= UDE_MAX_WINDOWS ||
        !manager->windows[manager->active_index].in_use ||
        manager->windows[manager->active_index].state == UDE_WINDOW_STATE_MINIMIZED ||
        manager->windows[manager->active_index].workspace_hidden)
        return NULL;

    return (ude_window *)&manager->windows[manager->active_index];
}

ude_window *ude_wm_window_by_identifier(ude_window_manager *manager, int identifier)
{
    if (manager == NULL)
        return NULL;

    for (int index = 0; index < UDE_MAX_WINDOWS; index++) {
        if (manager->windows[index].in_use && manager->windows[index].identifier == identifier)
            return (ude_window *)&manager->windows[index];
    }

    return NULL;
}

ude_window *ude_wm_window_by_title(ude_window_manager *manager, const char *title)
{
    if (manager == NULL || title == NULL)
        return NULL;

    for (int index = 0; index < UDE_MAX_WINDOWS; index++) {
        if (manager->windows[index].in_use && strcmp(manager->windows[index].title, title) == 0)
            return (ude_window *)&manager->windows[index];
    }

    return NULL;
}

int ude_wm_visible_window_count(ude_window_manager *manager)
{
    return manager != NULL ? manager->stack_count : 0;
}

ude_window *ude_wm_visible_window_at(ude_window_manager *manager, int stack_position)
{
    if (manager == NULL || stack_position < 0 || stack_position >= manager->stack_count)
        return NULL;

    return &manager->windows[manager->stack[stack_position]];
}

void ude_wm_focus_window(ude_window_manager *manager, ude_window *window)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use || window->state == UDE_WINDOW_STATE_MINIMIZED ||
        window->workspace_hidden)
        return;

    manager->active_index = slot_index;
}

void ude_wm_raise_window(ude_window_manager *manager, ude_window *window)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use || window->state == UDE_WINDOW_STATE_MINIMIZED ||
        window->workspace_hidden)
        return;

    ude_wm_stack_append(manager, slot_index);
    manager->active_index = slot_index;
}

void ude_wm_move_window(ude_window_manager *manager, ude_window *window, int x, int y)
{
    if (manager == NULL || window == NULL || !window->in_use ||
        window->state == UDE_WINDOW_STATE_MAXIMIZED ||
        window->state == UDE_WINDOW_STATE_FULLSCREEN)
        return;

    window->frame.x = x;
    window->frame.y = y;
    ude_wm_clamp_frame_to_work_area(manager, &window->frame, true);

    if (window->state == UDE_WINDOW_STATE_NORMAL)
        window->restore_frame = window->frame;
}

void ude_wm_resize_window(ude_window_manager *manager, ude_window *window, int width, int height)
{
    ude_rect work_area;

    if (manager == NULL || window == NULL || !window->in_use || !window->resizable ||
        window->state == UDE_WINDOW_STATE_MAXIMIZED ||
        window->state == UDE_WINDOW_STATE_FULLSCREEN)
        return;

    work_area = manager->work_area;
    if (width < UDE_WINDOW_MINIMUM_WIDTH)
        width = UDE_WINDOW_MINIMUM_WIDTH;
    if (height < UDE_WINDOW_MINIMUM_HEIGHT)
        height = UDE_WINDOW_MINIMUM_HEIGHT;

    if (window->frame.x + width > work_area.x + work_area.width)
        width = work_area.x + work_area.width - window->frame.x;
    if (window->frame.y + height > work_area.y + work_area.height)
        height = work_area.y + work_area.height - window->frame.y;

    if (width < UDE_WINDOW_MINIMUM_WIDTH) {
        window->frame.x = work_area.x + work_area.width - UDE_WINDOW_MINIMUM_WIDTH;
        width = UDE_WINDOW_MINIMUM_WIDTH;
    }
    if (height < UDE_WINDOW_MINIMUM_HEIGHT) {
        window->frame.y = work_area.y + work_area.height - UDE_WINDOW_MINIMUM_HEIGHT;
        height = UDE_WINDOW_MINIMUM_HEIGHT;
    }

    window->frame.width = width;
    window->frame.height = height;

    if (window->state == UDE_WINDOW_STATE_NORMAL)
        window->restore_frame = window->frame;
}

bool ude_wm_minimize_window(ude_window_manager *manager, ude_window *window)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use || !window->minimizable ||
        window->state == UDE_WINDOW_STATE_MINIMIZED || window->workspace_hidden)
        return false;

    ude_wm_stack_remove(manager, slot_index);
    window->state = UDE_WINDOW_STATE_MINIMIZED;

    if (manager->active_index == slot_index)
        manager->active_index = manager->stack_count > 0 ? manager->stack[manager->stack_count - 1]
                                                         : -1;

    return true;
}

bool ude_wm_maximize_window(ude_window_manager *manager, ude_window *window)
{
    if (manager == NULL || window == NULL || !window->in_use || !window->maximizable)
        return false;

    if (window->state == UDE_WINDOW_STATE_MAXIMIZED ||
        window->state == UDE_WINDOW_STATE_FULLSCREEN)
        return ude_wm_restore_window(manager, window);

    if (window->state == UDE_WINDOW_STATE_MINIMIZED) {
        if (window->workspace_hidden)
            window->workspace_hidden = false;
        ude_wm_stack_append(manager, ude_wm_slot_index(manager, window));
    } else {
        window->restore_frame = window->frame;
    }

    window->frame = manager->work_area;
    window->state = UDE_WINDOW_STATE_MAXIMIZED;
    window->workspace = manager->current_workspace;
    ude_wm_raise_window(manager, window);
    return true;
}

bool ude_wm_restore_window(ude_window_manager *manager, ude_window *window)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use || window->state == UDE_WINDOW_STATE_NORMAL)
        return false;

    if (window->workspace_hidden || window->workspace != manager->current_workspace) {
        window->workspace = manager->current_workspace;
        window->workspace_hidden = false;
    }
    window->state = UDE_WINDOW_STATE_NORMAL;
    window->frame = window->restore_frame;
    ude_wm_stack_append(manager, slot_index);
    manager->active_index = slot_index;
    return true;
}

ude_rect ude_wm_window_title_area(const ude_window *window)
{
    int title_height;

    if (window == NULL)
        return ude_rect_make(0, 0, 0, 0);

    title_height = window->manager != NULL ? window->manager->theme->title_height : 22;
    return ude_rect_make(window->frame.x, window->frame.y, window->frame.width, title_height);
}

ude_rect ude_wm_window_content_area(const ude_window *window)
{
    int border_width;
    int title_height;
    int content_x;
    int content_y;

    if (window == NULL)
        return ude_rect_make(0, 0, 0, 0);

    border_width = window->manager != NULL ? window->manager->theme->border_width : 1;
    title_height = window->manager != NULL ? window->manager->theme->title_height : 22;
    content_x = window->frame.x + border_width;
    content_y = window->frame.y + title_height;

    return ude_rect_make(content_x, content_y,
                         window->frame.width - border_width * 2,
                         window->frame.height - title_height - border_width);
}

static int ude_wm_title_button_size(const ude_window *window)
{
    int title_height = window->manager != NULL ? window->manager->theme->title_height : 22;
    int button_size = title_height - 8;

    return button_size > 8 ? button_size : 8;
}

static ude_rect ude_wm_title_button_area(const ude_window *window, int button_position)
{
    int button_size = ude_wm_title_button_size(window);
    int margin = 4;
    int button_y = window->frame.y + (window->manager->theme->title_height - button_size) / 2;
    int right_edge = window->frame.x + window->frame.width - margin;

    return ude_rect_make(right_edge - button_size * (button_position + 1) -
                             button_position * margin,
                         button_y, button_size, button_size);
}

ude_rect ude_wm_close_button_area(const ude_window *window)
{
    if (window == NULL)
        return ude_rect_make(0, 0, 0, 0);

    return ude_wm_title_button_area(window, 0);
}

ude_rect ude_wm_minimize_button_area(const ude_window *window)
{
    if (window == NULL)
        return ude_rect_make(0, 0, 0, 0);

    return ude_wm_title_button_area(window, 2);
}

ude_rect ude_wm_maximize_button_area(const ude_window *window)
{
    if (window == NULL)
        return ude_rect_make(0, 0, 0, 0);

    return ude_wm_title_button_area(window, 1);
}

ude_wm_hit ude_wm_hit_test(ude_window_manager *manager, int x, int y)
{
    ude_wm_hit hit = {NULL, UDE_WM_HIT_NONE};

    if (manager == NULL)
        return hit;

    for (int position = manager->stack_count - 1; position >= 0; position--) {
        ude_window *window = &manager->windows[manager->stack[position]];
        ude_rect frame = window->frame;

        if (!window->in_use || window->workspace_hidden ||
            window->state == UDE_WINDOW_STATE_MINIMIZED)
            continue;
        if (!ude_rect_contains(frame, x, y))
            continue;

        hit.window = window;
        if (window->closable && ude_rect_contains(ude_wm_close_button_area(window), x, y)) {
            hit.region = UDE_WM_HIT_CLOSE_BUTTON;
            return hit;
        }
        if (window->maximizable && ude_rect_contains(ude_wm_maximize_button_area(window), x, y)) {
            hit.region = UDE_WM_HIT_MAXIMIZE_BUTTON;
            return hit;
        }
        if (window->minimizable && ude_rect_contains(ude_wm_minimize_button_area(window), x, y)) {
            hit.region = UDE_WM_HIT_MINIMIZE_BUTTON;
            return hit;
        }
        if (ude_rect_contains(ude_wm_window_title_area(window), x, y)) {
            hit.region = UDE_WM_HIT_TITLE;
            return hit;
        }
        if (window->resizable && window->state == UDE_WINDOW_STATE_NORMAL &&
            x >= frame.x + frame.width - 14 && y >= frame.y + frame.height - 14) {
            hit.region = UDE_WM_HIT_RESIZE_CORNER;
            return hit;
        }

        hit.region = UDE_WM_HIT_CONTENT;
        return hit;
    }

    return hit;
}

bool ude_wm_pointer_press(ude_window_manager *manager, int x, int y, uint8_t button)
{
    ude_wm_hit hit;
    int slot_index;

    if (manager == NULL || button != UDE_MOUSE_BUTTON_LEFT)
        return false;

    hit = ude_wm_hit_test(manager, x, y);
    if (hit.window == NULL)
        return false;

    slot_index = ude_wm_slot_index(manager, hit.window);
    if (slot_index < 0)
        return false;

    ude_wm_raise_window(manager, hit.window);

    switch (hit.region) {
    case UDE_WM_HIT_CLOSE_BUTTON:
        ude_wm_close_window(manager, hit.window);
        return true;
    case UDE_WM_HIT_MINIMIZE_BUTTON:
        ude_wm_minimize_window(manager, hit.window);
        return true;
    case UDE_WM_HIT_MAXIMIZE_BUTTON:
        if (hit.window->state == UDE_WINDOW_STATE_MAXIMIZED)
            ude_wm_restore_window(manager, hit.window);
        else
            ude_wm_maximize_window(manager, hit.window);
        return true;
    case UDE_WM_HIT_TITLE:
        if (hit.window->state != UDE_WINDOW_STATE_NORMAL)
            return true;

        manager->drag_mode = UDE_WM_DRAG_MOVE;
        manager->drag_window_index = slot_index;
        manager->drag_start_frame = hit.window->frame;
        manager->drag_start_pointer_x = x;
        manager->drag_start_pointer_y = y;
        manager->drag_offset_x = x - hit.window->frame.x;
        manager->drag_offset_y = y - hit.window->frame.y;
        return true;
    case UDE_WM_HIT_RESIZE_CORNER:
        manager->drag_mode = UDE_WM_DRAG_RESIZE;
        manager->drag_window_index = slot_index;
        manager->drag_start_frame = hit.window->frame;
        manager->drag_start_pointer_x = x;
        manager->drag_start_pointer_y = y;
        return true;
    case UDE_WM_HIT_CONTENT:
    case UDE_WM_HIT_NONE:
    default:
        return false;
    }
}

void ude_wm_pointer_move(ude_window_manager *manager, int x, int y)
{
    ude_window *window;

    if (manager == NULL || manager->drag_mode == UDE_WM_DRAG_NONE ||
        manager->drag_window_index < 0)
        return;

    window = &manager->windows[manager->drag_window_index];
    if (!window->in_use) {
        manager->drag_mode = UDE_WM_DRAG_NONE;
        return;
    }

    if (manager->drag_mode == UDE_WM_DRAG_MOVE) {
        ude_wm_move_window(manager, window, x - manager->drag_offset_x,
                           y - manager->drag_offset_y);
        return;
    }

    ude_wm_resize_window(manager, window,
                         manager->drag_start_frame.width + x - manager->drag_start_pointer_x,
                         manager->drag_start_frame.height + y - manager->drag_start_pointer_y);
}

void ude_wm_pointer_release(ude_window_manager *manager)
{
    if (manager == NULL)
        return;

    manager->drag_mode = UDE_WM_DRAG_NONE;
    manager->drag_window_index = -1;
}

bool ude_wm_set_workspace_count(ude_window_manager *manager, int count)
{
    if (manager == NULL || count < 1 || count > UDE_MAX_WORKSPACES)
        return false;

    for (int slot = 0; slot < UDE_MAX_WINDOWS; slot++) {
        ude_window *window = &manager->windows[slot];
        if (window->in_use && window->workspace >= count) {
            ude_wm_move_window_to_workspace(manager, window, count - 1);
        }
    }
    manager->workspace_count = count;
    if (manager->current_workspace >= count)
        ude_wm_switch_workspace(manager, count - 1);
    return true;
}

bool ude_wm_switch_workspace(ude_window_manager *manager, int index)
{
    int previous;

    if (manager == NULL || index < 0 || index >= manager->workspace_count)
        return false;
    if (index == manager->current_workspace)
        return true;
    if (manager->show_desktop)
        ude_wm_toggle_show_desktop(manager);

    previous = manager->current_workspace;
    manager->current_workspace = index;
    manager->drag_mode = UDE_WM_DRAG_NONE;
    manager->drag_window_index = -1;

    for (int slot = 0; slot < UDE_MAX_WINDOWS; slot++) {
        ude_window *window = &manager->windows[slot];
        if (!window->in_use)
            continue;

        if (window->sticky || window->workspace == index) {
            if (window->workspace_hidden) {
                window->workspace_hidden = false;
                window->state = window->hidden_state;
                if (window->state != UDE_WINDOW_STATE_MINIMIZED)
                    ude_wm_stack_append(manager, slot);
            }
        } else if (!window->workspace_hidden &&
                   window->state != UDE_WINDOW_STATE_MINIMIZED) {
            window->hidden_state = window->state;
            window->workspace_hidden = true;
            ude_wm_stack_remove(manager, slot);
        }
    }

    manager->active_index = -1;
    for (int position = manager->stack_count - 1; position >= 0; position--) {
        ude_window *window = &manager->windows[manager->stack[position]];
        if (window->in_use && (window->sticky || window->workspace == index) &&
            !window->workspace_hidden && window->state != UDE_WINDOW_STATE_MINIMIZED) {
            manager->active_index = manager->stack[position];
            break;
        }
    }
    (void)previous;
    return true;
}

bool ude_wm_move_window_to_workspace(ude_window_manager *manager, ude_window *window,
                                     int workspace)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use || workspace < 0 ||
        workspace >= manager->workspace_count)
        return false;
    if (window->workspace == workspace)
        return true;

    window->workspace = workspace;
    if (workspace == manager->current_workspace) {
        if (window->workspace_hidden) {
            window->workspace_hidden = false;
            window->state = window->hidden_state;
            if (window->state != UDE_WINDOW_STATE_MINIMIZED)
                ude_wm_stack_append(manager, slot_index);
            manager->active_index = slot_index;
        }
        return true;
    }

    if (!window->workspace_hidden && window->state != UDE_WINDOW_STATE_MINIMIZED) {
        window->hidden_state = window->state;
        window->workspace_hidden = true;
        ude_wm_stack_remove(manager, slot_index);
        if (manager->active_index == slot_index)
            manager->active_index = manager->stack_count > 0
                                        ? manager->stack[manager->stack_count - 1]
                                        : -1;
    }
    return true;
}

bool ude_wm_window_on_current_workspace(const ude_window_manager *manager,
                                        const ude_window *window)
{
    return manager != NULL && window != NULL && window->in_use && !window->workspace_hidden &&
           (window->sticky || window->workspace == manager->current_workspace);
}

void ude_wm_set_sticky(ude_window_manager *manager, ude_window *window, bool sticky)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use)
        return;

    window->sticky = sticky;
    if (sticky && window->workspace_hidden) {
        window->workspace_hidden = false;
        window->state = window->hidden_state;
        if (window->state != UDE_WINDOW_STATE_MINIMIZED)
            ude_wm_stack_append(manager, slot_index);
    }
}

bool ude_wm_snap_window(ude_window_manager *manager, ude_window *window, ude_wm_snap_zone zone)
{
    ude_rect area;
    int half_width;
    int half_height;

    if (manager == NULL || window == NULL || !window->in_use || zone == UDE_WM_SNAP_NONE)
        return false;
    if (window->state == UDE_WINDOW_STATE_FULLSCREEN)
        return false;

    if (window->state == UDE_WINDOW_STATE_MAXIMIZED)
        ude_wm_restore_window(manager, window);
    else if (window->state == UDE_WINDOW_STATE_NORMAL)
        window->restore_frame = window->frame;

    area = manager->work_area;
    half_width = area.width / 2;
    half_height = area.height / 2;
    window->state = UDE_WINDOW_STATE_NORMAL;
    window->snap_zone = (int)zone;
    window->workspace = manager->current_workspace;
    window->workspace_hidden = false;

    switch (zone) {
    case UDE_WM_SNAP_LEFT:
        window->frame = ude_rect_make(area.x, area.y, half_width, area.height);
        break;
    case UDE_WM_SNAP_RIGHT:
        window->frame = ude_rect_make(area.x + half_width, area.y,
                                      area.width - half_width, area.height);
        break;
    case UDE_WM_SNAP_TOP:
        window->frame = ude_rect_make(area.x, area.y, area.width, half_height);
        break;
    case UDE_WM_SNAP_BOTTOM:
        window->frame = ude_rect_make(area.x, area.y + half_height, area.width,
                                      area.height - half_height);
        break;
    case UDE_WM_SNAP_TOP_LEFT:
        window->frame = ude_rect_make(area.x, area.y, half_width, half_height);
        break;
    case UDE_WM_SNAP_TOP_RIGHT:
        window->frame = ude_rect_make(area.x + half_width, area.y,
                                      area.width - half_width, half_height);
        break;
    case UDE_WM_SNAP_BOTTOM_LEFT:
        window->frame = ude_rect_make(area.x, area.y + half_height, half_width,
                                      area.height - half_height);
        break;
    case UDE_WM_SNAP_BOTTOM_RIGHT:
        window->frame = ude_rect_make(area.x + half_width, area.y + half_height,
                                      area.width - half_width, area.height - half_height);
        break;
    default:
        return false;
    }

    ude_wm_raise_window(manager, window);
    return true;
}

bool ude_wm_toggle_fullscreen(ude_window_manager *manager, ude_window *window)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use)
        return false;

    if (window->state == UDE_WINDOW_STATE_FULLSCREEN)
        return ude_wm_restore_window(manager, window);

    window->restore_frame = window->frame;
    window->frame = manager->work_area;
    window->state = UDE_WINDOW_STATE_FULLSCREEN;
    window->workspace = manager->current_workspace;
    window->workspace_hidden = false;
    window->snap_zone = UDE_WM_SNAP_NONE;
    ude_wm_stack_append(manager, slot_index);
    manager->active_index = slot_index;
    return true;
}

bool ude_wm_toggle_show_desktop(ude_window_manager *manager)
{
    if (manager == NULL)
        return false;

    if (!manager->show_desktop) {
        manager->show_desktop_count = 0;
        for (int position = 0; position < manager->stack_count; position++) {
            int slot = manager->stack[position];
            ude_window *window = &manager->windows[slot];
            if (!window->in_use || window->state == UDE_WINDOW_STATE_MINIMIZED)
                continue;
            if (manager->show_desktop_count >= UDE_MAX_WINDOWS)
                break;
            manager->show_desktop_slots[manager->show_desktop_count] = slot;
            manager->show_desktop_states[manager->show_desktop_count] = window->state;
            manager->show_desktop_count++;
        }
        for (int index = 0; index < manager->show_desktop_count; index++) {
            ude_window *window = &manager->windows[manager->show_desktop_slots[index]];
            ude_wm_stack_remove(manager, manager->show_desktop_slots[index]);
            window->state = UDE_WINDOW_STATE_MINIMIZED;
        }
        manager->active_index = -1;
        manager->show_desktop = true;
    } else {
        for (int index = 0; index < manager->show_desktop_count; index++) {
            ude_window *window = &manager->windows[manager->show_desktop_slots[index]];
            if (!window->in_use || window->workspace_hidden)
                continue;
            window->state = manager->show_desktop_states[index];
            ude_wm_stack_append(manager, manager->show_desktop_slots[index]);
        }
        if (manager->stack_count > 0)
            manager->active_index = manager->stack[manager->stack_count - 1];
        manager->show_desktop = false;
        manager->show_desktop_count = 0;
    }
    return true;
}

ude_window *ude_wm_focus_next(ude_window_manager *manager)
{
    int position;

    if (manager == NULL || manager->stack_count == 0)
        return NULL;

    position = 0;
    for (int index = 0; index < manager->stack_count; index++) {
        if (manager->stack[index] == manager->active_index) {
            position = (index + 1) % manager->stack_count;
            break;
        }
    }
    ude_wm_raise_window(manager, &manager->windows[manager->stack[position]]);
    return ude_wm_active_window(manager);
}

ude_window *ude_wm_focus_previous(ude_window_manager *manager)
{
    int position;

    if (manager == NULL || manager->stack_count == 0)
        return NULL;

    position = manager->stack_count - 1;
    for (int index = 0; index < manager->stack_count; index++) {
        if (manager->stack[index] == manager->active_index) {
            position = (index + manager->stack_count - 1) % manager->stack_count;
            break;
        }
    }
    ude_wm_raise_window(manager, &manager->windows[manager->stack[position]]);
    return ude_wm_active_window(manager);
}

bool ude_wm_add_rule(ude_window_manager *manager, const ude_wm_rule *rule)
{
    if (manager == NULL || rule == NULL || rule->title_contains[0] == '\0')
        return false;

    for (int index = 0; index < UDE_WM_MAX_RULES; index++) {
        if (!manager->rules[index].in_use) {
            manager->rules[index] = *rule;
            manager->rules[index].in_use = true;
            return true;
        }
    }
    return false;
}

void ude_wm_clear_rules(ude_window_manager *manager)
{
    if (manager == NULL)
        return;
    memset(manager->rules, 0, sizeof(manager->rules));
}
