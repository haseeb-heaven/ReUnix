/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_editor_window.h"

#include <stdio.h>
#include <string.h>

#include "ude/ude_font.h"
#include "ude/ude_platform.h"

#define EDITOR_MAX_WINDOWS 4
#define EDITOR_TOOLBAR_HEIGHT 46
#define EDITOR_STATUS_HEIGHT 20
#define EDITOR_LINE_HEIGHT 14

typedef enum editor_button_id {
    EDITOR_BTN_NEW = 0,
    EDITOR_BTN_OPEN,
    EDITOR_BTN_SAVE,
    EDITOR_BTN_COPY,
    EDITOR_BTN_PASTE,
    EDITOR_BTN_CLEAR,
    EDITOR_BTN_COUNT
} editor_button_id;

static const char *editor_button_labels[EDITOR_BTN_COUNT] = {
    "New", "Open", "Save", "Copy", "Paste", "Clear"
};

typedef struct ude_editor_window {
    bool in_use;
    ude_window *window;
    char file_path[UDE_PATH_CAPACITY];
    char buffer[UDE_EDITOR_BUFFER_CAPACITY];
    size_t length;
    size_t cursor;
    int scroll_line;
    bool editing_path;
    bool modified;
    char status[96];
} ude_editor_window;

static ude_editor_window editor_windows[EDITOR_MAX_WINDOWS];

static ude_rect
editor_path_rect(ude_rect content_area)
{
    return ude_rect_make(content_area.x + 4, content_area.y + 3, content_area.width - 8, 18);
}

static ude_rect
editor_button_rect(ude_rect content_area, int button_index)
{
    int cursor_x = content_area.x + 4;
    for (int i = 0; i < button_index; i++) {
        cursor_x += ude_font_text_width(editor_button_labels[i], 1) + 14 + 4;
    }
    return ude_rect_make(cursor_x, content_area.y + 24,
                         ude_font_text_width(editor_button_labels[button_index], 1) + 14, 18);
}

static void
editor_cursor_line_col(const ude_editor_window *ed, int *out_line, int *out_col)
{
    int line = 0;
    int col = 0;
    for (size_t i = 0; i < ed->cursor && i < ed->length; i++) {
        if (ed->buffer[i] == '\n') {
            line++;
            col = 0;
        } else {
            col++;
        }
    }
    if (out_line != NULL) {
        *out_line = line;
    }
    if (out_col != NULL) {
        *out_col = col;
    }
}

static void
editor_load_file(ude_editor_window *ed, const char *path)
{
    char error[UDE_ERROR_CAPACITY] = {0};
    size_t out_len = 0;

    if (path != NULL && path[0] != '\0') {
        snprintf(ed->file_path, sizeof(ed->file_path), "%s", path);
    }
    if (ude_platform_read_file(ed->file_path, ed->buffer, sizeof(ed->buffer), &out_len,
                               error, sizeof(error))) {
        ed->length = out_len;
        ed->cursor = 0;
        ed->scroll_line = 0;
        ed->modified = false;
        snprintf(ed->status, sizeof(ed->status), "Opened %s (%u bytes)",
                 ed->file_path, (unsigned int)out_len);
    } else {
        ed->buffer[0] = '\0';
        ed->length = 0;
        ed->cursor = 0;
        ed->scroll_line = 0;
        ed->modified = false;
        snprintf(ed->status, sizeof(ed->status), "New buffer: %s", ed->file_path);
    }
}

static void
editor_save_file(ude_editor_window *ed)
{
    char error[UDE_ERROR_CAPACITY] = {0};
    if (ed->file_path[0] == '\0') {
        snprintf(ed->file_path, sizeof(ed->file_path), "/tmp/notes.txt");
    }
    if (ude_platform_write_file(ed->file_path, ed->buffer, ed->length, error, sizeof(error))) {
        ed->modified = false;
        snprintf(ed->status, sizeof(ed->status), "Saved %s (%u bytes)",
                 ed->file_path, (unsigned int)ed->length);
    } else {
        snprintf(ed->status, sizeof(ed->status), "Save failed: %s", error);
    }
}

static void
editor_insert_char(ude_editor_window *ed, char ch)
{
    if (ed->length + 1U >= sizeof(ed->buffer)) {
        return;
    }
    memmove(ed->buffer + ed->cursor + 1, ed->buffer + ed->cursor,
            ed->length - ed->cursor + 1U);
    ed->buffer[ed->cursor] = ch;
    ed->cursor++;
    ed->length++;
    ed->modified = true;
}

static void
editor_backspace(ude_editor_window *ed)
{
    if (ed->cursor == 0 || ed->length == 0) {
        return;
    }
    memmove(ed->buffer + ed->cursor - 1, ed->buffer + ed->cursor,
            ed->length - ed->cursor + 1U);
    ed->cursor--;
    ed->length--;
    ed->modified = true;
}

static void
editor_delete_char(ude_editor_window *ed)
{
    if (ed->cursor >= ed->length || ed->length == 0) {
        return;
    }
    memmove(ed->buffer + ed->cursor, ed->buffer + ed->cursor + 1,
            ed->length - ed->cursor);
    ed->length--;
    ed->modified = true;
}

static void
editor_move_vertical(ude_editor_window *ed, int delta_lines)
{
    size_t cur_start = ed->cursor;
    size_t col;

    while (cur_start > 0 && ed->buffer[cur_start - 1] != '\n') {
        cur_start--;
    }
    col = ed->cursor - cur_start;

    if (delta_lines < 0) {
        size_t prev_end;
        size_t prev_start;
        size_t prev_len;

        if (cur_start == 0) {
            return;
        }
        prev_end = cur_start - 1U;
        prev_start = prev_end;
        while (prev_start > 0 && ed->buffer[prev_start - 1] != '\n') {
            prev_start--;
        }
        prev_len = prev_end - prev_start;
        ed->cursor = prev_start + (col < prev_len ? col : prev_len);
        return;
    }

    if (delta_lines > 0) {
        size_t cur_end = ed->cursor;
        size_t next_start;
        size_t next_end;
        size_t next_len;

        while (cur_end < ed->length && ed->buffer[cur_end] != '\n') {
            cur_end++;
        }
        if (cur_end >= ed->length) {
            return;
        }
        next_start = cur_end + 1U;
        next_end = next_start;
        while (next_end < ed->length && ed->buffer[next_end] != '\n') {
            next_end++;
        }
        next_len = next_end - next_start;
        ed->cursor = next_start + (col < next_len ? col : next_len);
    }
}

static void
editor_copy_line(ude_editor_window *ed)
{
    if (ed->editing_path) {
        ude_clipboard_set(ed->file_path);
        snprintf(ed->status, sizeof(ed->status), "Copied path to clipboard");
        return;
    }

    size_t start = ed->cursor;
    size_t end = ed->cursor;
    char line[UDE_EDITOR_BUFFER_CAPACITY];
    size_t len;

    while (start > 0 && ed->buffer[start - 1] != '\n') {
        start--;
    }
    while (end < ed->length && ed->buffer[end] != '\n') {
        end++;
    }
    len = end - start;
    if (len >= sizeof(line)) {
        len = sizeof(line) - 1U;
    }
    if (len > 0) {
        memcpy(line, ed->buffer + start, len);
    }
    line[len] = '\0';
    ude_clipboard_set(line);
    snprintf(ed->status, sizeof(ed->status), "Copied %u chars", (unsigned int)len);
}

static void
editor_paste(ude_editor_window *ed)
{
    const char *clip = ude_clipboard_get();
    size_t pasted = 0;

    if (clip == NULL || clip[0] == '\0') {
        snprintf(ed->status, sizeof(ed->status), "Clipboard is empty");
        return;
    }

    if (ed->editing_path) {
        size_t plen = strlen(ed->file_path);
        for (size_t i = 0; clip[i] != '\0' && clip[i] != '\n' && clip[i] != '\r'; i++) {
            if ((unsigned char)clip[i] >= 0x20 && (unsigned char)clip[i] < 0x7f &&
                plen + 1U < sizeof(ed->file_path)) {
                ed->file_path[plen++] = clip[i];
                ed->file_path[plen] = '\0';
                pasted++;
            }
        }
        snprintf(ed->status, sizeof(ed->status), "Pasted %u chars into path",
                 (unsigned int)pasted);
        return;
    }

    for (size_t i = 0; clip[i] != '\0'; i++) {
        char c = clip[i];
        if (c == '\n' || ((unsigned char)c >= 0x20 && (unsigned char)c < 0x7f)) {
            editor_insert_char(ed, c);
            pasted++;
        }
    }
    snprintf(ed->status, sizeof(ed->status), "Pasted %u chars", (unsigned int)pasted);
}

static void
editor_draw(ude_window *window, ude_framebuffer *framebuffer, ude_rect content_area, void *context)
{
    ude_editor_window *ed = (ude_editor_window *)context;
    ude_rect path_rect = editor_path_rect(content_area);
    ude_rect text_area = ude_rect_make(content_area.x + 2,
                                       content_area.y + EDITOR_TOOLBAR_HEIGHT,
                                       content_area.width - 4,
                                       content_area.height - EDITOR_TOOLBAR_HEIGHT -
                                           EDITOR_STATUS_HEIGHT);
    ude_rect status_area = ude_rect_make(content_area.x,
                                         content_area.y + content_area.height -
                                             EDITOR_STATUS_HEIGHT,
                                         content_area.width, EDITOR_STATUS_HEIGHT);
    int cur_line = 0;
    int cur_col = 0;
    int visible_lines;
    int line_index = 0;
    size_t pos = 0;
    char footer[128];

    (void)window;
    if (ed == NULL) {
        return;
    }

    ude_fb_fill_rect(framebuffer, content_area, (ude_color){244, 246, 250});

    ude_fb_fill_rect(framebuffer, path_rect, (ude_color){255, 255, 255});
    ude_fb_draw_outline(framebuffer, path_rect, 1,
                        ed->editing_path ? (ude_color){42, 116, 176}
                                         : (ude_color){150, 162, 178});
    ude_fb_draw_text(framebuffer, path_rect.x + 4, path_rect.y + 5, ed->file_path,
                     (ude_color){24, 30, 40}, 1, path_rect);

    for (int i = 0; i < EDITOR_BTN_COUNT; i++) {
        ude_rect btn = editor_button_rect(content_area, i);
        ude_fb_fill_rect(framebuffer, btn, (ude_color){214, 224, 236});
        ude_fb_draw_outline(framebuffer, btn, 1, (ude_color){120, 134, 152});
        ude_fb_draw_text(framebuffer, btn.x + 7,
                         btn.y + (btn.height - ude_font_text_height(1)) / 2,
                         editor_button_labels[i], (ude_color){24, 32, 44}, 1, btn);
    }

    ude_fb_fill_rect(framebuffer, text_area, (ude_color){255, 255, 255});
    ude_fb_draw_outline(framebuffer, text_area, 1, (ude_color){180, 190, 204});

    editor_cursor_line_col(ed, &cur_line, &cur_col);
    visible_lines = text_area.height / EDITOR_LINE_HEIGHT;
    if (visible_lines < 1) {
        visible_lines = 1;
    }
    if (cur_line < ed->scroll_line) {
        ed->scroll_line = cur_line;
    } else if (cur_line >= ed->scroll_line + visible_lines) {
        ed->scroll_line = cur_line - visible_lines + 1;
    }

    while (pos <= ed->length) {
        size_t line_start = pos;
        char line_buf[256];
        size_t line_len;

        while (pos < ed->length && ed->buffer[pos] != '\n') {
            pos++;
        }
        line_len = pos - line_start;
        if (line_len >= sizeof(line_buf)) {
            line_len = sizeof(line_buf) - 1U;
        }
        if (line_len > 0) {
            memcpy(line_buf, ed->buffer + line_start, line_len);
        }
        line_buf[line_len] = '\0';

        if (line_index >= ed->scroll_line && line_index < ed->scroll_line + visible_lines) {
            int draw_y = text_area.y + 4 + (line_index - ed->scroll_line) * EDITOR_LINE_HEIGHT;
            ude_fb_draw_text(framebuffer, text_area.x + 6, draw_y, line_buf,
                             (ude_color){22, 28, 38}, 1, text_area);
            if (!ed->editing_path && line_index == cur_line) {
                char prefix[256];
                int prefix_len = cur_col < (int)sizeof(prefix) - 1 ? cur_col
                                                                   : (int)sizeof(prefix) - 1;
                int cursor_x;
                if (prefix_len > 0) {
                    memcpy(prefix, line_buf, (size_t)prefix_len);
                }
                prefix[prefix_len] = '\0';
                cursor_x = text_area.x + 6 + ude_font_text_width(prefix, 1);
                ude_fb_fill_rect(framebuffer, ude_rect_make(cursor_x, draw_y, 2, 11),
                                 (ude_color){30, 100, 200});
            }
        }

        if (pos >= ed->length) {
            break;
        }
        pos++;
        line_index++;
    }

    ude_fb_fill_rect(framebuffer, status_area, (ude_color){228, 234, 242});
    snprintf(footer, sizeof(footer), "Ln %d, Col %d  %s  |  %s",
             cur_line + 1, cur_col + 1, ed->modified ? "[Modified]" : "[Saved]", ed->status);
    ude_fb_draw_text(framebuffer, status_area.x + 6, status_area.y + 6, footer,
                     (ude_color){40, 48, 60}, 1, status_area);
}

static bool
editor_event(ude_window *window, const ude_event *event, void *context)
{
    ude_editor_window *ed = (ude_editor_window *)context;
    ude_rect content_area;

    if (ed == NULL || event == NULL) {
        return false;
    }
    content_area = ude_wm_window_content_area(window);

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        int x = event->data.mouse.x;
        int y = event->data.mouse.y;
        ude_rect path_rect = editor_path_rect(content_area);

        if (ude_rect_contains(path_rect, x, y)) {
            ed->editing_path = true;
            return true;
        }
        ed->editing_path = false;

        for (int i = 0; i < EDITOR_BTN_COUNT; i++) {
            if (ude_rect_contains(editor_button_rect(content_area, i), x, y)) {
                if (i == EDITOR_BTN_NEW) {
                    ed->buffer[0] = '\0';
                    ed->length = 0;
                    ed->cursor = 0;
                    ed->scroll_line = 0;
                    ed->modified = false;
                    snprintf(ed->file_path, sizeof(ed->file_path), "/tmp/notes.txt");
                    snprintf(ed->status, sizeof(ed->status), "New document");
                } else if (i == EDITOR_BTN_OPEN) {
                    editor_load_file(ed, ed->file_path);
                } else if (i == EDITOR_BTN_SAVE) {
                    editor_save_file(ed);
                } else if (i == EDITOR_BTN_COPY) {
                    editor_copy_line(ed);
                } else if (i == EDITOR_BTN_PASTE) {
                    editor_paste(ed);
                } else if (i == EDITOR_BTN_CLEAR) {
                    ed->buffer[0] = '\0';
                    ed->length = 0;
                    ed->cursor = 0;
                    ed->modified = true;
                    snprintf(ed->status, sizeof(ed->status), "Cleared buffer");
                }
                return true;
            }
        }
        return true;
    }

    if (event->type != UDE_EVENT_KEY_DOWN) {
        return false;
    }

    if (ed->editing_path) {
        size_t plen = strlen(ed->file_path);
        int key = event->data.key.keycode;
        char ch = event->data.key.character;
        uint32_t mods = event->data.key.modifiers;
        if ((mods & UDE_MODIFIER_CONTROL) != 0 &&
            (ch == 'c' || ch == 'C' || ch == 0x03)) {
            editor_copy_line(ed);
            return true;
        }
        if ((mods & UDE_MODIFIER_CONTROL) != 0 &&
            (ch == 'v' || ch == 'V' || ch == 0x16)) {
            editor_paste(ed);
            return true;
        }
        if (key == UDE_KEY_ENTER || ch == '\r' || ch == '\n') {
            ed->editing_path = false;
            editor_load_file(ed, ed->file_path);
            return true;
        }
        if (key == UDE_KEY_ESCAPE) {
            ed->editing_path = false;
            return true;
        }
        if (key == UDE_KEY_BACKSPACE || ch == '\b' || ch == 127) {
            if (plen > 0) {
                ed->file_path[plen - 1] = '\0';
            }
            return true;
        }
        if ((unsigned char)ch >= 0x20 && (unsigned char)ch < 0x7f &&
            plen + 1U < sizeof(ed->file_path)) {
            ed->file_path[plen] = ch;
            ed->file_path[plen + 1] = '\0';
            return true;
        }
        return true;
    }

    switch (event->data.key.keycode) {
    case UDE_KEY_ENTER:
        editor_insert_char(ed, '\n');
        return true;
    case UDE_KEY_BACKSPACE:
        editor_backspace(ed);
        return true;
    case UDE_KEY_DELETE:
        editor_delete_char(ed);
        return true;
    case UDE_KEY_UP:
        editor_move_vertical(ed, -1);
        return true;
    case UDE_KEY_DOWN:
        editor_move_vertical(ed, 1);
        return true;
    case UDE_KEY_LEFT:
        if (ed->cursor > 0) {
            ed->cursor--;
        }
        return true;
    case UDE_KEY_RIGHT:
        if (ed->cursor < ed->length) {
            ed->cursor++;
        }
        return true;
    case UDE_KEY_HOME:
        while (ed->cursor > 0 && ed->buffer[ed->cursor - 1] != '\n') {
            ed->cursor--;
        }
        return true;
    case UDE_KEY_END:
        while (ed->cursor < ed->length && ed->buffer[ed->cursor] != '\n') {
            ed->cursor++;
        }
        return true;
    case UDE_KEY_TAB:
        editor_insert_char(ed, ' ');
        editor_insert_char(ed, ' ');
        return true;
    default: {
        char ch = event->data.key.character;
        if ((event->data.key.modifiers & UDE_MODIFIER_CONTROL) != 0) {
            if (ch == 's' || ch == 'S' || ch == 0x13) {
                editor_save_file(ed);
                return true;
            }
            if (ch == 'c' || ch == 'C' || ch == 0x03) {
                editor_copy_line(ed);
                return true;
            }
            if (ch == 'v' || ch == 'V' || ch == 0x16) {
                editor_paste(ed);
                return true;
            }
        }
        if ((unsigned char)ch >= 0x20 && (unsigned char)ch < 0x7f) {
            editor_insert_char(ed, ch);
            return true;
        }
        break;
    }
    }
    return false;
}

static void
editor_close(ude_window *window, void *context)
{
    ude_editor_window *ed = (ude_editor_window *)context;
    (void)window;
    if (ed != NULL) {
        memset(ed, 0, sizeof(*ed));
    }
}

bool
ude_editor_window_open(ude_window_manager *manager, const char *file_path)
{
    ude_editor_window *slot = NULL;
    ude_window *window;
    int offset;

    if (manager == NULL) {
        return false;
    }
    for (int i = 0; i < EDITOR_MAX_WINDOWS; i++) {
        if (!editor_windows[i].in_use) {
            slot = &editor_windows[i];
            offset = i * 24;
            break;
        }
    }
    if (slot == NULL) {
        return false;
    }

    memset(slot, 0, sizeof(*slot));
    window = ude_wm_create_window(manager, "Unix Editor",
                                  ude_rect_make(220 + offset, 90 + offset, 540, 380),
                                  UDE_WINDOW_KIND_EDITOR);
    if (window == NULL) {
        return false;
    }

    slot->in_use = true;
    slot->window = window;
    editor_load_file(slot, (file_path != NULL && file_path[0] != '\0')
                               ? file_path
                               : "/tmp/notes.txt");

    window->draw = editor_draw;
    window->handle_event = editor_event;
    window->close = editor_close;
    window->application_data = slot;
    window->application_context = slot;
    return true;
}

void
ude_editor_window_reset(void)
{
    memset(editor_windows, 0, sizeof(editor_windows));
}
