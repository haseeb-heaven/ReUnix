/* ReUnix project code; not part of original Research Unix V7. */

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
    ude_wm_copy_title(window->title, title);

    ude_wm_clamp_frame_to_work_area(manager, &window->frame, false);
    window->restore_frame = window->frame;
    ude_wm_stack_append(manager, slot_index);
    manager->active_index = slot_index;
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
        !manager->windows[manager->active_index].in_use)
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

    if (slot_index < 0 || !window->in_use || window->state == UDE_WINDOW_STATE_MINIMIZED)
        return;

    manager->active_index = slot_index;
}

void ude_wm_raise_window(ude_window_manager *manager, ude_window *window)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use || window->state == UDE_WINDOW_STATE_MINIMIZED)
        return;

    ude_wm_stack_append(manager, slot_index);
    manager->active_index = slot_index;
}

void ude_wm_move_window(ude_window_manager *manager, ude_window *window, int x, int y)
{
    if (manager == NULL || window == NULL || !window->in_use ||
        window->state == UDE_WINDOW_STATE_MAXIMIZED)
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
        window->state == UDE_WINDOW_STATE_MAXIMIZED)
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
        window->state == UDE_WINDOW_STATE_MINIMIZED)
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

    if (window->state == UDE_WINDOW_STATE_MAXIMIZED)
        return ude_wm_restore_window(manager, window);

    if (window->state == UDE_WINDOW_STATE_MINIMIZED)
        ude_wm_stack_append(manager, ude_wm_slot_index(manager, window));
    else
        window->restore_frame = window->frame;

    window->frame = manager->work_area;
    window->state = UDE_WINDOW_STATE_MAXIMIZED;
    ude_wm_raise_window(manager, window);
    return true;
}

bool ude_wm_restore_window(ude_window_manager *manager, ude_window *window)
{
    int slot_index = ude_wm_slot_index(manager, window);

    if (slot_index < 0 || !window->in_use || window->state == UDE_WINDOW_STATE_NORMAL)
        return false;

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
