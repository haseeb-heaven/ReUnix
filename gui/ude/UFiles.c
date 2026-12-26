/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/UFiles.h"

#include <stdio.h>
#include <string.h>

#include "ude/ude_font.h"

typedef struct ude_fileman_window {
    bool in_use;
    ude_file_manager manager;
    ude_window *window;
    ude_fileman_file_open_function open_file;
    void *open_file_context;
    int last_click_index;
    uint64_t last_click_ticks;
    bool context_menu_open;
    int context_menu_x;
    int context_menu_y;
} ude_fileman_window;

typedef enum ude_fileman_button {
    UDE_FILEMAN_BUTTON_OPEN = 0,
    UDE_FILEMAN_BUTTON_UP,
    UDE_FILEMAN_BUTTON_HOME,
    UDE_FILEMAN_BUTTON_REFRESH,
    UDE_FILEMAN_BUTTON_NEW_FILE,
    UDE_FILEMAN_BUTTON_NEW_DIRECTORY,
    UDE_FILEMAN_BUTTON_COPY,
    UDE_FILEMAN_BUTTON_PASTE,
    UDE_FILEMAN_BUTTON_RENAME,
    UDE_FILEMAN_BUTTON_DELETE,
    UDE_FILEMAN_BUTTON_COUNT
} ude_fileman_button;

static const char *fileman_button_labels[UDE_FILEMAN_BUTTON_COUNT] = {
    "Open", "Up", "Home", "Refresh", "New File", "New Dir", "Copy", "Paste", "Rename", "Delete",
};

#define FILEMAN_CONTEXT_ITEM_COUNT 12
static const char *fileman_context_labels[FILEMAN_CONTEXT_ITEM_COUNT] = {
    "Open", "New File", "New Folder", "Copy", "Paste", "Copy Path", "Rename", "Delete",
    "Compress", "Extract", "Find...", "Permissions..."
};

static ude_fileman_window fileman_windows[UDE_FILE_MANAGER_WINDOW_CAPACITY];

void ude_fileman_window_set_gui_callback(ude_fileman_file_open_function open_gui, void *context)
{
    (void)open_gui;
    (void)context;
}

static int ude_fileman_window_toolbar_height(void)
{
    return 46;
}

static int ude_fileman_window_status_height(void)
{
    return 18;
}

static int ude_fileman_window_row_height(void)
{
    return 18;
}

static ude_rect ude_fileman_window_button_area(ude_rect content_area, int button_index)
{
    int cursor_x = content_area.x + 4;

    for (int index = 0; index < button_index; index++) {
        int label_width = ude_font_text_width(fileman_button_labels[index], 1);
        cursor_x += label_width + 10 + 4;
    }

    return ude_rect_make(cursor_x, content_area.y + 24,
                         ude_font_text_width(fileman_button_labels[button_index], 1) + 10, 18);
}

static void ude_fileman_window_draw_icon(ude_framebuffer *framebuffer, int x, int y,
                                         bool directory, ude_color color)
{
    if (directory) {
        ude_fb_fill_rect(framebuffer, ude_rect_make(x, y + 2, 10, 8), color);
        ude_fb_fill_rect(framebuffer, ude_rect_make(x + 1, y, 4, 2), color);
        return;
    }

    ude_fb_draw_outline(framebuffer, ude_rect_make(x, y, 9, 11), 1, color);
    ude_fb_draw_hline(framebuffer, x + 2, y + 3, 5, color);
    ude_fb_draw_hline(framebuffer, x + 2, y + 5, 5, color);
    ude_fb_draw_hline(framebuffer, x + 2, y + 7, 5, color);
}

static void ude_fileman_window_draw_row(ude_framebuffer *framebuffer, ude_rect list_area,
                                        int row, const ude_directory_entry *entry, bool selected)
{
    ude_color row_text = {30, 38, 50};
    ude_rect row_area = ude_rect_make(list_area.x,
                                      list_area.y + row * ude_fileman_window_row_height(),
                                      list_area.width - 1, ude_fileman_window_row_height());
    char size_text[32];
    char perm_text[8];
    int size_width;
    int text_baseline;

    if (selected)
        ude_fb_fill_rect(framebuffer, row_area, (ude_color){176, 208, 238});
    ude_fileman_window_draw_icon(framebuffer, row_area.x + 4, row_area.y + 3,
                                 entry->is_directory, row_text);
    text_baseline = row_area.y + (row_area.height - ude_font_text_height(1)) / 2;
    ude_fb_draw_text(framebuffer, row_area.x + 20, text_baseline, entry->name, row_text, 1,
                     row_area);

    if (entry->is_directory)
        snprintf(size_text, sizeof(size_text), "<DIR>");
    else
        snprintf(size_text, sizeof(size_text), "%u", (unsigned)entry->size);
    size_width = ude_font_text_width(size_text, 1);
    snprintf(perm_text, sizeof(perm_text), "%c%o%o%o", entry->is_directory ? 'd' : '-',
             (entry->mode >> 6) & 7U, (entry->mode >> 3) & 7U, entry->mode & 7U);
    ude_fb_draw_text(framebuffer, row_area.x + row_area.width - size_width - 68, text_baseline,
                     perm_text, (ude_color){120, 132, 150}, 1, row_area);
    ude_fb_draw_text(framebuffer, row_area.x + row_area.width - size_width - 4, text_baseline,
                     size_text, (ude_color){86, 98, 116}, 1, row_area);
}

static void ude_fileman_window_draw_prompt(ude_framebuffer *framebuffer, ude_rect content_area,
                                           const ude_file_manager *manager, int status_y)
{
    const char *prompt_label = "Name:";
    ude_rect prompt_area = ude_rect_make(content_area.x + 8, status_y - 26,
                                         content_area.width - 16, 24);

    if (manager->prompt_action == UDE_FILE_MANAGER_PROMPT_DELETE)
        prompt_label = "Confirm:";
    else if (manager->prompt_action == UDE_FILE_MANAGER_PROMPT_SEARCH)
        prompt_label = "Find:";
    else if (manager->prompt_action == UDE_FILE_MANAGER_PROMPT_CHMOD)
        prompt_label = "Mode:";
    ude_fb_fill_rect(framebuffer, prompt_area, (ude_color){255, 248, 214});
    ude_fb_draw_outline(framebuffer, prompt_area, 1, (ude_color){160, 140, 70});
    ude_fb_draw_text(framebuffer, prompt_area.x + 4, prompt_area.y + 8, prompt_label,
                     (ude_color){60, 48, 20}, 1, prompt_area);
    ude_fb_draw_text(framebuffer, prompt_area.x + 52, prompt_area.y + 8, manager->prompt_text,
                     (ude_color){30, 24, 8}, 1, prompt_area);
}

static void ude_fileman_window_draw_context_menu(ude_framebuffer *framebuffer,
                                                 const ude_fileman_window *fileman_window,
                                                 ude_rect content_area)
{
    ude_rect menu_box = ude_rect_make(fileman_window->context_menu_x,
                                      fileman_window->context_menu_y, 128,
                                      FILEMAN_CONTEXT_ITEM_COUNT * 22 + 4);

    if (menu_box.x + menu_box.width > content_area.x + content_area.width)
        menu_box.x = content_area.x + content_area.width - menu_box.width - 2;
    if (menu_box.y + menu_box.height > content_area.y + content_area.height)
        menu_box.y = content_area.y + content_area.height - menu_box.height - 2;
    ude_fb_fill_rect(framebuffer, menu_box, (ude_color){246, 248, 252});
    ude_fb_draw_outline(framebuffer, menu_box, 1, (ude_color){60, 76, 98});
    for (int idx = 0; idx < FILEMAN_CONTEXT_ITEM_COUNT; idx++) {
        ude_rect item_rect = ude_rect_make(menu_box.x + 2, menu_box.y + 2 + idx * 22,
                                           menu_box.width - 4, 22);
        ude_fb_draw_text(framebuffer, item_rect.x + 8, item_rect.y + 6,
                         fileman_context_labels[idx], (ude_color){24, 30, 42}, 1, item_rect);
    }
}

static void ude_fileman_window_draw(ude_window *window, ude_framebuffer *framebuffer,
                                    ude_rect content_area, void *context)
{
    ude_fileman_window *fileman_window = (ude_fileman_window *)context;
    ude_file_manager *manager;
    ude_rect path_area;
    ude_rect list_area;
    ude_rect status_area;
    int visible_rows;

    (void)window;
    if (fileman_window == NULL)
        return;

    manager = &fileman_window->manager;
    ude_fb_fill_rect(framebuffer, content_area, (ude_color){246, 248, 251});

    path_area = ude_rect_make(content_area.x + 4, content_area.y + 3, content_area.width - 8, 18);
    ude_fb_fill_rect(framebuffer, path_area, (ude_color){255, 255, 255});
    ude_fb_draw_outline(framebuffer, path_area, 1, (ude_color){150, 162, 178});
    ude_fb_draw_text(framebuffer, path_area.x + 3, path_area.y + 5, manager->current_path,
                     (ude_color){28, 34, 44}, 1, path_area);

    for (int index = 0; index < UDE_FILEMAN_BUTTON_COUNT; index++) {
        ude_rect button_area = ude_fileman_window_button_area(content_area, index);

        ude_fb_fill_rect(framebuffer, button_area, (ude_color){214, 224, 236});
        ude_fb_draw_outline(framebuffer, button_area, 1, (ude_color){120, 134, 152});
        ude_fb_draw_text(framebuffer, button_area.x + 5,
                         button_area.y + (button_area.height - ude_font_text_height(1)) / 2,
                         fileman_button_labels[index], (ude_color){26, 34, 46}, 1, button_area);
    }

    status_area = ude_rect_make(content_area.x, content_area.y + content_area.height -
                                                  ude_fileman_window_status_height(),
                                content_area.width, ude_fileman_window_status_height());
    list_area = ude_rect_make(content_area.x + 2,
                              content_area.y + ude_fileman_window_toolbar_height(),
                              content_area.width - 4,
                              content_area.height - ude_fileman_window_toolbar_height() -
                                  ude_fileman_window_status_height());
    ude_fb_fill_rect(framebuffer, list_area, (ude_color){252, 253, 255});
    visible_rows = list_area.height / ude_fileman_window_row_height();
    if (visible_rows < 0)
        visible_rows = 0;

    if (manager->selected_index < manager->scroll_offset)
        manager->scroll_offset = manager->selected_index;
    if (manager->selected_index >= manager->scroll_offset + visible_rows)
        manager->scroll_offset = manager->selected_index - visible_rows + 1;
    if (manager->scroll_offset < 0)
        manager->scroll_offset = 0;

    for (int row = 0; row < visible_rows; row++) {
        int entry_index = manager->scroll_offset + row;

        if (entry_index >= manager->entry_count)
            break;
        ude_fileman_window_draw_row(framebuffer, list_area, row, &manager->entries[entry_index],
                                    entry_index == manager->selected_index);
    }

    ude_fb_fill_rect(framebuffer, status_area, (ude_color){232, 238, 246});
    ude_fb_draw_hline(framebuffer, status_area.x, status_area.y, status_area.width,
                      (ude_color){184, 196, 212});
    ude_fb_draw_text(framebuffer, status_area.x + 4,
                     status_area.y + (status_area.height - ude_font_text_height(1)) / 2,
                     manager->status, (ude_color){54, 66, 84}, 1, status_area);

    if (manager->prompt_active)
        ude_fileman_window_draw_prompt(framebuffer, content_area, manager, status_area.y);
    if (fileman_window->context_menu_open)
        ude_fileman_window_draw_context_menu(framebuffer, fileman_window, content_area);
}

static void ude_fileman_window_activate(ude_fileman_window *fileman_window)
{
    const ude_directory_entry *entry;
    char target_path[UDE_PATH_CAPACITY];

    entry = ude_fileman_selected_entry(&fileman_window->manager);
    if (entry == NULL)
        return;

    if (entry->is_directory) {
        ude_fileman_activate_selection(&fileman_window->manager);
        return;
    }

    if (fileman_window->open_file != NULL &&
        ude_platform_join_path(target_path, sizeof(target_path),
                               fileman_window->manager.current_path, entry->name)) {
        if (fileman_window->open_file(fileman_window->open_file_context, target_path))
            ude_fileman_set_status(&fileman_window->manager, "Opening file");
        else
            ude_fileman_set_status(&fileman_window->manager, "No editor is available");
        return;
    }

    ude_fileman_set_status(&fileman_window->manager, "No editor is available");
}

static void ude_fileman_window_copy_path(ude_fileman_window *fileman_window)
{
    ude_file_manager *manager = &fileman_window->manager;
    const ude_directory_entry *entry = ude_fileman_selected_entry(manager);
    char full_path[UDE_PATH_CAPACITY];
    char status[UDE_FILE_MANAGER_STATUS_CAPACITY];

    if (entry != NULL &&
        ude_platform_join_path(full_path, sizeof(full_path), manager->current_path, entry->name)) {
        ude_clipboard_set(full_path);
        snprintf(status, sizeof(status), "Copied path: %.160s", full_path);
    } else {
        ude_clipboard_set(manager->current_path);
        snprintf(status, sizeof(status), "Copied path: %.160s", manager->current_path);
    }
    ude_fileman_set_status(manager, status);
}

static void ude_fileman_window_press_button(ude_fileman_window *fileman_window, int button_index)
{
    ude_file_manager *manager = &fileman_window->manager;

    switch ((ude_fileman_button)button_index) {
    case UDE_FILEMAN_BUTTON_OPEN:
        ude_fileman_window_activate(fileman_window);
        break;
    case UDE_FILEMAN_BUTTON_UP:
        ude_fileman_go_up(manager);
        break;
    case UDE_FILEMAN_BUTTON_HOME:
        ude_fileman_go_home(manager);
        break;
    case UDE_FILEMAN_BUTTON_REFRESH:
        ude_fileman_refresh(manager);
        ude_fileman_set_status(manager, "Directory refreshed");
        break;
    case UDE_FILEMAN_BUTTON_NEW_FILE:
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_NEW_FILE);
        break;
    case UDE_FILEMAN_BUTTON_NEW_DIRECTORY:
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_NEW_DIRECTORY);
        break;
    case UDE_FILEMAN_BUTTON_COPY:
        ude_fileman_copy_to_clipboard(manager);
        break;
    case UDE_FILEMAN_BUTTON_PASTE:
        ude_fileman_paste_from_clipboard(manager);
        break;
    case UDE_FILEMAN_BUTTON_RENAME:
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_RENAME);
        break;
    case UDE_FILEMAN_BUTTON_DELETE:
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_DELETE);
        break;
    case UDE_FILEMAN_BUTTON_COUNT:
    default:
        break;
    }
}

static bool ude_fileman_window_mouse_down(ude_fileman_window *fileman_window,
                                          ude_rect content_area, int local_x, int local_y)
{
    ude_file_manager *manager = &fileman_window->manager;

    if (fileman_window->context_menu_open) {
        ude_rect menu_box = ude_rect_make(fileman_window->context_menu_x,
                                          fileman_window->context_menu_y, 128,
                                          FILEMAN_CONTEXT_ITEM_COUNT * 22 + 4);
        int abs_x = content_area.x + local_x;
        int abs_y = content_area.y + local_y;

        if (menu_box.x + menu_box.width > content_area.x + content_area.width)
            menu_box.x = content_area.x + content_area.width - menu_box.width - 2;
        if (menu_box.y + menu_box.height > content_area.y + content_area.height)
            menu_box.y = content_area.y + content_area.height - menu_box.height - 2;

        fileman_window->context_menu_open = false;
        if (ude_rect_contains(menu_box, abs_x, abs_y)) {
            int idx = (abs_y - (menu_box.y + 2)) / 22;
            if (idx == 0)
                ude_fileman_window_activate(fileman_window);
            else if (idx == 1)
                ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_NEW_FILE);
            else if (idx == 2)
                ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_NEW_DIRECTORY);
            else if (idx == 3)
                ude_fileman_copy_to_clipboard(manager);
            else if (idx == 4)
                ude_fileman_paste_from_clipboard(manager);
            else if (idx == 5)
                ude_fileman_window_copy_path(fileman_window);
            else if (idx == 6)
                ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_RENAME);
            else if (idx == 7)
                ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_DELETE);
            else if (idx == 8)
                ude_fileman_compress_selected(manager);
            else if (idx == 9)
                ude_fileman_extract_selected(manager);
            else if (idx == 10)
                ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_SEARCH);
            else if (idx == 11)
                ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_CHMOD);
            return true;
        }
        return true;
    }

    if (local_y >= 24 && local_y < 24 + 20) {
        for (int index = 0; index < UDE_FILEMAN_BUTTON_COUNT; index++) {
            ude_rect button_area = ude_fileman_window_button_area(content_area, index);
            if (ude_rect_contains(button_area, local_x + content_area.x,
                                  local_y + content_area.y)) {
                ude_fileman_window_press_button(fileman_window, index);
                return true;
            }
        }
    }

    int list_top = ude_fileman_window_toolbar_height();
    if (local_y >= list_top) {
        int row = (local_y - list_top) / ude_fileman_window_row_height();
        int entry_index = manager->scroll_offset + row;

        if (entry_index >= 0 && entry_index < manager->entry_count) {
            uint64_t current_ticks = ude_platform_ticks_milliseconds();
            bool activate = manager->selected_index == entry_index &&
                            current_ticks - fileman_window->last_click_ticks < 1500;

            ude_fileman_set_selection(manager, entry_index);
            fileman_window->last_click_index = entry_index;
            fileman_window->last_click_ticks = current_ticks;
            if (activate) {
                ude_fileman_window_activate(fileman_window);
                fileman_window->last_click_index = -1;
            }
            return true;
        }
    }

    return false;
}

static bool ude_fileman_window_event(ude_window *window, const ude_event *event, void *context)
{
    ude_fileman_window *fileman_window = (ude_fileman_window *)context;
    ude_file_manager *manager;
    ude_rect content_area;

    (void)window;
    if (fileman_window == NULL || event == NULL)
        return false;

    manager = &fileman_window->manager;
    content_area = ude_wm_window_content_area(window);

    if (event->type == UDE_EVENT_MOUSE_WHEEL) {
        manager->scroll_offset += event->data.mouse.wheel * 3;
        if (manager->scroll_offset < 0)
            manager->scroll_offset = 0;
        if (manager->scroll_offset >= manager->entry_count)
            manager->scroll_offset = manager->entry_count > 0 ? manager->entry_count - 1 : 0;
        return true;
    }

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_RIGHT) {
        int local_y = event->data.mouse.y - content_area.y;
        int list_top = ude_fileman_window_toolbar_height();
        if (local_y >= list_top) {
            int row = (local_y - list_top) / ude_fileman_window_row_height();
            int entry_index = manager->scroll_offset + row;
            if (entry_index >= 0 && entry_index < manager->entry_count) {
                ude_fileman_set_selection(manager, entry_index);
            }
        }
        fileman_window->context_menu_open = true;
        fileman_window->context_menu_x = event->data.mouse.x;
        fileman_window->context_menu_y = event->data.mouse.y;
        return true;
    }

    if (event->type == UDE_EVENT_MOUSE_DOWN) {
        int local_x = event->data.mouse.x - content_area.x;
        int local_y = event->data.mouse.y - content_area.y;
        return ude_fileman_window_mouse_down(fileman_window, content_area, local_x, local_y);
    }

    if (event->type != UDE_EVENT_KEY_DOWN)
        return false;

    if (manager->prompt_active) {
        if ((event->data.key.modifiers & UDE_MODIFIER_CONTROL) != 0 &&
            (event->data.key.character == 'v' || event->data.key.character == 'V' ||
             event->data.key.character == 0x16)) {
            const char *clip = ude_clipboard_get();
            for (size_t i = 0; clip[i] != '\0' && clip[i] != '\n' && clip[i] != '\r'; i++) {
                ude_fileman_prompt_append(manager, clip[i]);
            }
            return true;
        }
        switch (event->data.key.keycode) {
        case UDE_KEY_ENTER:
            ude_fileman_apply_prompt(manager);
            return true;
        case UDE_KEY_ESCAPE:
            ude_fileman_cancel_prompt(manager);
            return true;
        case UDE_KEY_BACKSPACE:
            ude_fileman_prompt_backspace(manager);
            return true;
        default:
            if (event->data.key.character != '\0')
                ude_fileman_prompt_append(manager, event->data.key.character);
            return true;
        }
    }

    if ((event->data.key.modifiers & UDE_MODIFIER_CONTROL) != 0 &&
        (event->data.key.character == 'c' || event->data.key.character == 'C' ||
         event->data.key.character == 0x03)) {
        ude_fileman_copy_to_clipboard(manager);
        return true;
    }
    if ((event->data.key.modifiers & UDE_MODIFIER_CONTROL) != 0 &&
        (event->data.key.character == 'v' || event->data.key.character == 'V' ||
         event->data.key.character == 0x16)) {
        ude_fileman_paste_from_clipboard(manager);
        return true;
    }

    switch (event->data.key.keycode) {
    case UDE_KEY_UP:
        ude_fileman_set_selection(manager, manager->selected_index - 1);
        return true;
    case UDE_KEY_DOWN:
        ude_fileman_set_selection(manager, manager->selected_index + 1);
        return true;
    case UDE_KEY_ENTER:
        ude_fileman_window_activate(fileman_window);
        return true;
    case UDE_KEY_BACKSPACE:
        ude_fileman_go_up(manager);
        return true;
    default:
        break;
    }

    switch (event->data.key.character) {
    case 'n':
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_NEW_DIRECTORY);
        return true;
    case 'c':
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_COPY);
        return true;
    case 'm':
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_RENAME);
        return true;
    case 'd':
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_DELETE);
        return true;
    case 'r':
        ude_fileman_refresh(manager);
        return true;
    case 'h':
        ude_fileman_go_home(manager);
        return true;
    case 'f':
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_SEARCH);
        return true;
    case 'p':
        ude_fileman_begin_prompt(manager, UDE_FILE_MANAGER_PROMPT_CHMOD);
        return true;
    default:
        return false;
    }
}

static void ude_fileman_window_close(ude_window *window, void *context)
{
    ude_fileman_window *fileman_window = (ude_fileman_window *)context;

    (void)window;
    if (fileman_window == NULL)
        return;

    fileman_window->in_use = false;
    fileman_window->window = NULL;
}

void ude_fileman_window_reset(void)
{
    memset(fileman_windows, 0, sizeof(fileman_windows));
}

bool ude_fileman_window_open(ude_window_manager *manager, const char *path,
                             ude_fileman_file_open_function open_file, void *context)
{
    ude_fileman_window *fileman_window = NULL;
    ude_window *window;
    int free_index = -1;

    for (int index = 0; index < UDE_FILE_MANAGER_WINDOW_CAPACITY; index++) {
        if (!fileman_windows[index].in_use) {
            free_index = index;
            break;
        }
    }

    if (free_index < 0)
        return false;

    fileman_window = &fileman_windows[free_index];
    memset(fileman_window, 0, sizeof(*fileman_window));
    if (!ude_fileman_initialize(&fileman_window->manager, path))
        return false;

    window = ude_wm_create_window(manager, "Unix - Files", ude_rect_make(180, 120, 560, 360),
                                  UDE_WINDOW_KIND_FILE_MANAGER);
    if (window == NULL)
        return false;

    fileman_window->in_use = true;
    fileman_window->window = window;
    fileman_window->open_file = open_file;
    fileman_window->open_file_context = context;
    fileman_window->last_click_index = -1;
    window->application_data = fileman_window;
    window->application_context = fileman_window;
    window->draw = ude_fileman_window_draw;
    window->handle_event = ude_fileman_window_event;
    window->close = ude_fileman_window_close;

    return true;
}

int ude_fileman_window_count(void)
{
    int count = 0;

    for (int index = 0; index < UDE_FILE_MANAGER_WINDOW_CAPACITY; index++) {
        if (fileman_windows[index].in_use)
            count++;
    }

    return count;
}

const char *ude_fileman_window_path(int index)
{
    if (index < 0 || index >= UDE_FILE_MANAGER_WINDOW_CAPACITY || !fileman_windows[index].in_use)
        return "";

    return fileman_windows[index].manager.current_path;
}
