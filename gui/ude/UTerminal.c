/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/UTerminal.h"

#include <string.h>

#include "ude/ude_font.h"
#include "ude/ude_terminal.h"

#define TERM_CONTEXT_ITEMS 4

static const char *term_context_labels[TERM_CONTEXT_ITEMS] = {
    "Copy Input", "Paste", "Clear Screen", "Reset Scroll"
};

typedef struct ude_terminal_window {
    bool in_use;
    ude_terminal terminal;
    ude_window *window;
    int scroll_back;
    bool context_menu_open;
    int context_menu_x;
    int context_menu_y;
} ude_terminal_window;

static ude_terminal_window terminal_windows[UDE_TERMINAL_WINDOW_CAPACITY];

static void ude_terminal_window_draw(ude_window *window, ude_framebuffer *framebuffer,
                                     ude_rect content_area, void *context)
{
    ude_terminal_window *terminal_window = (ude_terminal_window *)context;
    ude_color background = {12, 14, 18};
    ude_color foreground = {214, 226, 238};
    ude_color muted = {130, 146, 162};
    int line_height = ude_font_text_height(1) + 1;
    int visible_rows;

    (void)window;
    if (terminal_window == NULL)
        return;

    ude_fb_fill_rect(framebuffer, content_area, background);
    visible_rows = (content_area.height - 8) / line_height;
    if (visible_rows < 1)
        visible_rows = 1;
    if (visible_rows > UDE_TERMINAL_ROWS)
        visible_rows = UDE_TERMINAL_ROWS;

    int total_lines = terminal_window->terminal.line_count;
    int max_scroll = total_lines > visible_rows ? total_lines - visible_rows : 0;
    if (terminal_window->scroll_back < 0)
        terminal_window->scroll_back = 0;
    if (terminal_window->scroll_back > max_scroll)
        terminal_window->scroll_back = max_scroll;
    int start_line = max_scroll - terminal_window->scroll_back;

    for (int row = 0; row < visible_rows; row++) {
        int idx = start_line + row;
        const char *line;

        if (idx >= total_lines)
            break;
        line = ude_terminal_line_at(&terminal_window->terminal, idx);
        ude_fb_draw_text(framebuffer, content_area.x + 4, content_area.y + 4 + row * line_height,
                         line, foreground, 1, content_area);
    }

    if (terminal_window->terminal.process_started) {
        int cursor_row = (total_lines > 0 ? total_lines - 1 : 0) - start_line;
        int cursor_x = content_area.x + 4 +
                       terminal_window->terminal.cursor_column * ude_font_advance(1);
        int cursor_y = content_area.y + 4 + cursor_row * line_height;
        const char *suggest = ude_terminal_autosuggestion(&terminal_window->terminal);

        if (cursor_row >= 0 && cursor_row < visible_rows &&
            cursor_y + ude_font_text_height(1) < content_area.y + content_area.height) {
            if (suggest[0] != '\0') {
                int end_x = content_area.x + 4 +
                            (terminal_window->terminal.prompt_column +
                             terminal_window->terminal.input_length) *
                                ude_font_advance(1);
                ude_fb_draw_text(framebuffer, end_x, cursor_y, suggest,
                                 (ude_color){110, 128, 152}, 1, content_area);
            }
            ude_fb_fill_rect(framebuffer, ude_rect_make(cursor_x, cursor_y, 5,
                                                        ude_font_text_height(1)),
                             foreground);
        }
    } else {
        ude_fb_draw_text(framebuffer, content_area.x + 4,
                         content_area.y + content_area.height - line_height - 2,
                         terminal_window->terminal.status, muted, 1, content_area);
    }

    if (terminal_window->context_menu_open) {
        ude_rect mbox = ude_rect_make(terminal_window->context_menu_x,
                                      terminal_window->context_menu_y, 122,
                                      TERM_CONTEXT_ITEMS * 22 + 4);
        if (mbox.x + mbox.width > content_area.x + content_area.width)
            mbox.x = content_area.x + content_area.width - mbox.width - 2;
        if (mbox.y + mbox.height > content_area.y + content_area.height)
            mbox.y = content_area.y + content_area.height - mbox.height - 2;
        ude_fb_fill_rect(framebuffer, mbox, (ude_color){28, 36, 52});
        ude_fb_draw_outline(framebuffer, mbox, 1, (ude_color){72, 110, 160});
        for (int idx = 0; idx < TERM_CONTEXT_ITEMS; idx++) {
            ude_rect irec = ude_rect_make(mbox.x + 2, mbox.y + 2 + idx * 22, mbox.width - 4, 22);
            ude_fb_draw_text(framebuffer, irec.x + 8, irec.y + 6, term_context_labels[idx],
                             foreground, 1, irec);
        }
    }
}

static bool ude_terminal_window_event(ude_window *window, const ude_event *event, void *context)
{
    ude_terminal_window *terminal_window = (ude_terminal_window *)context;

    if (terminal_window == NULL || event == NULL)
        return false;

    if (event->type == UDE_EVENT_MOUSE_WHEEL) {
        terminal_window->scroll_back -= event->data.mouse.wheel * 3;
        if (terminal_window->scroll_back < 0)
            terminal_window->scroll_back = 0;
        return true;
    }

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_RIGHT) {
        terminal_window->context_menu_open = true;
        terminal_window->context_menu_x = event->data.mouse.x;
        terminal_window->context_menu_y = event->data.mouse.y;
        return true;
    }

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        if (terminal_window->context_menu_open) {
            ude_rect content_area = ude_wm_window_content_area(window);
            ude_rect mbox = ude_rect_make(terminal_window->context_menu_x,
                                          terminal_window->context_menu_y, 122,
                                          TERM_CONTEXT_ITEMS * 22 + 4);
            if (mbox.x + mbox.width > content_area.x + content_area.width)
                mbox.x = content_area.x + content_area.width - mbox.width - 2;
            if (mbox.y + mbox.height > content_area.y + content_area.height)
                mbox.y = content_area.y + content_area.height - mbox.height - 2;
            terminal_window->context_menu_open = false;
            if (ude_rect_contains(mbox, event->data.mouse.x, event->data.mouse.y)) {
                int idx = (event->data.mouse.y - (mbox.y + 2)) / 22;
                if (idx == 0) {
                    ude_clipboard_set(terminal_window->terminal.input_line);
                } else if (idx == 1) {
                    ude_terminal_handle_key_event(&terminal_window->terminal, 0, 'v',
                                                  UDE_MODIFIER_CONTROL);
                } else if (idx == 2) {
                    ude_terminal_clear(&terminal_window->terminal);
                    terminal_window->scroll_back = 0;
                } else if (idx == 3) {
                    terminal_window->scroll_back = 0;
                }
            }
            return true;
        }
        return true;
    }

    if (event->type == UDE_EVENT_KEY_DOWN) {
        terminal_window->scroll_back = 0;
        terminal_window->context_menu_open = false;
        ude_terminal_handle_key_event(&terminal_window->terminal, event->data.key.keycode,
                                      event->data.key.character, event->data.key.modifiers);
        return true;
    }

    return event->type == UDE_EVENT_MOUSE_UP;
}

static void ude_terminal_window_close(ude_window *window, void *context)
{
    ude_terminal_window *terminal_window = (ude_terminal_window *)context;

    (void)window;
    if (terminal_window == NULL)
        return;

    ude_terminal_stop(&terminal_window->terminal);
    terminal_window->in_use = false;
    terminal_window->window = NULL;
}

void ude_terminal_window_reset(void)
{
    for (int index = 0; index < UDE_TERMINAL_WINDOW_CAPACITY; index++) {
        if (terminal_windows[index].in_use)
            ude_terminal_stop(&terminal_windows[index].terminal);
    }

    memset(terminal_windows, 0, sizeof(terminal_windows));
}

static ude_terminal_window *ude_terminal_window_allocate(ude_window_manager *manager,
                                                         const char *working_directory,
                                                         const char *command)
{
    ude_terminal_window *terminal_window = NULL;
    int free_index = -1;
    ude_window *window;

    for (int index = 0; index < UDE_TERMINAL_WINDOW_CAPACITY; index++) {
        if (!terminal_windows[index].in_use) {
            free_index = index;
            break;
        }
    }

    if (free_index < 0)
        return NULL;

    terminal_window = &terminal_windows[free_index];
    memset(terminal_window, 0, sizeof(*terminal_window));
    if (!ude_terminal_initialize(&terminal_window->terminal, working_directory)) {
        terminal_window->in_use = false;
        return NULL;
    }

    window = ude_wm_create_window(manager, "Unix - Terminal", ude_rect_make(80, 80, 560, 340),
                                 UDE_WINDOW_KIND_TERMINAL);
    if (window == NULL) {
        ude_terminal_stop(&terminal_window->terminal);
        return NULL;
    }

    terminal_window->in_use = true;
    terminal_window->window = window;
    window->application_data = terminal_window;
    window->application_context = terminal_window;
    window->draw = ude_terminal_window_draw;
    window->handle_event = ude_terminal_window_event;
    window->close = ude_terminal_window_close;

    if (command != NULL && command[0] != '\0') {
        size_t cmd_len = strlen(command);
        ude_terminal_send_text(&terminal_window->terminal, command);
        if (command[cmd_len - 1] != '\n') {
            ude_terminal_send_text(&terminal_window->terminal, "\n");
        }
    }

    return terminal_window;
}

bool ude_terminal_window_open(ude_window_manager *manager, const char *working_directory)
{
    return ude_terminal_window_allocate(manager, working_directory, NULL) != NULL;
}

bool ude_terminal_window_run_command(ude_window_manager *manager, const char *working_directory,
                                     const char *command)
{
    return ude_terminal_window_allocate(manager, working_directory, command) != NULL;
}

int ude_terminal_window_pump_all(void)
{
    int total_bytes = 0;

    for (int index = 0; index < UDE_TERMINAL_WINDOW_CAPACITY; index++) {
        if (!terminal_windows[index].in_use)
            continue;

        int bytes_read = ude_terminal_pump(&terminal_windows[index].terminal);
        if (bytes_read > 0)
            total_bytes += bytes_read;
    }

    return total_bytes;
}

int ude_terminal_window_count(void)
{
    int count = 0;

    for (int index = 0; index < UDE_TERMINAL_WINDOW_CAPACITY; index++) {
        if (terminal_windows[index].in_use)
            count++;
    }

    return count;
}
