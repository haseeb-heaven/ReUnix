/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/UEditor.h"

#include <stdio.h>
#include <string.h>

#include "ude/ude_font.h"
#include "ude/ude_platform.h"
#include "ude/vi_mode.h"

#define EDITOR_MAX_WINDOWS 2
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
    EDITOR_BTN_VI,
    EDITOR_BTN_COUNT
} editor_button_id;

static const char *editor_button_labels[EDITOR_BTN_COUNT] = {
    "New", "Open", "Save", "Copy", "Paste", "Clear", "Vim"
};

#define EDITOR_CONTEXT_ITEMS 5

static const char *editor_context_labels[EDITOR_CONTEXT_ITEMS] = {
    "Copy Line", "Paste", "Open File...", "Save", "Clear"
};

typedef struct ude_editor_window {
    bool in_use;
    ude_window *window;
    char file_path[UDE_PATH_CAPACITY];
    char buffer[UDE_EDITOR_BUFFER_CAPACITY];
    size_t length;
    size_t cursor;
    int scroll_line;
    bool cursor_moved;
    bool editing_path;
    bool modified;
    bool context_menu_open;
    int context_menu_x;
    int context_menu_y;
    bool open_dialog_open;
    bool vi_close_requested;
    vi_state vi;
    char dialog_dir[UDE_PATH_CAPACITY];
    int dialog_entry_count;
    int dialog_scroll;
    char status[96];
} ude_editor_window;

static ude_directory_entry editor_dialog_entries[UDE_DIRECTORY_ENTRY_CAPACITY];

static void editor_dialog_refresh(ude_editor_window *ed, const char *dir)
{
    char err[UDE_ERROR_CAPACITY] = {0};
    int count;

    if (dir != NULL && dir[0] != '\0') {
        snprintf(ed->dialog_dir, sizeof(ed->dialog_dir), "%s", dir);
    } else if (ed->dialog_dir[0] == '\0') {
        snprintf(ed->dialog_dir, sizeof(ed->dialog_dir), "/");
    }
    count = ude_platform_list_directory(ed->dialog_dir, editor_dialog_entries,
                                        UDE_DIRECTORY_ENTRY_CAPACITY, err, sizeof(err));
    ed->dialog_entry_count = count > 0 ? count : 0;
    ed->dialog_scroll = 0;
}

static void editor_open_file_dialog(ude_editor_window *ed)
{
    char start_dir[UDE_PATH_CAPACITY];
    const char *slash = strrchr(ed->file_path, '/');

    if (slash != NULL && slash != ed->file_path) {
        size_t len = (size_t)(slash - ed->file_path);
        if (len >= sizeof(start_dir)) {
            len = sizeof(start_dir) - 1U;
        }
        memcpy(start_dir, ed->file_path, len);
        start_dir[len] = '\0';
    } else {
        snprintf(start_dir, sizeof(start_dir), "/");
    }
    ed->open_dialog_open = true;
    ed->context_menu_open = false;
    ed->editing_path = false;
    editor_dialog_refresh(ed, start_dir);
}

static int editor_total_lines(const ude_editor_window *ed)
{
    int lines = 1;
    for (size_t i = 0; i < ed->length; i++) {
        if (ed->buffer[i] == '\n') {
            lines++;
        }
    }
    return lines;
}

static ude_editor_window editor_windows[EDITOR_MAX_WINDOWS];
static bool editor_vi_default_enabled = false;
static bool editor_vi_preference_loaded = false;
static ude_settings *editor_settings = NULL;

static void editor_load_vi_mode_preference(void)
{
    if (editor_vi_preference_loaded || editor_settings == NULL) {
        return;
    }
    editor_vi_preference_loaded = true;
    int val = ude_settings_get_int(editor_settings, "vi_mode", -1);
    if (val >= 0) {
        editor_vi_default_enabled = (val != 0);
    }
}

void ude_editor_set_settings(ude_settings *settings)
{
    editor_settings = settings;
    editor_load_vi_mode_preference();
}

void ude_editor_set_vi_mode(bool enabled)
{
    editor_vi_default_enabled = enabled;
    if (editor_settings != NULL) {
        ude_settings_set_int(editor_settings, "vi_mode", enabled ? 1 : 0);
    }
}

bool ude_editor_vi_mode_enabled(void)
{
    return editor_vi_default_enabled;
}

static void editor_reset_vi_state(ude_editor_window *ed)
{
    bool enabled = ed->vi.enabled;
    vi_init(&ed->vi, enabled);
}

static ude_rect
editor_path_rect(ude_rect content_area)
{
    return ude_rect_make(content_area.x + 4, content_area.y + 3, content_area.width - 8, 18);
}

static ude_rect
editor_button_rect(ude_rect content_area, int button_index, const char *label)
{
    int cursor_x = content_area.x + 4;
    for (int i = 0; i < button_index; i++) {
        const char *prev_label =
            (i == EDITOR_BTN_VI) ? "Vim On" : editor_button_labels[i];
        cursor_x += ude_font_text_width(prev_label, 1) + 14 + 4;
    }
    return ude_rect_make(cursor_x, content_area.y + 24,
                         ude_font_text_width(label, 1) + 14, 18);
}

static void editor_cursor_line_col(const ude_editor_window *ed, int *out_line, int *out_col)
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

static void editor_load_file(ude_editor_window *ed, const char *path)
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
        snprintf(ed->status, sizeof(ed->status), "Opened %.60s (%u bytes)",
                 ed->file_path, (unsigned int)out_len);
    } else {
        ed->buffer[0] = '\0';
        ed->length = 0;
        ed->cursor = 0;
        ed->scroll_line = 0;
        ed->modified = false;
        snprintf(ed->status, sizeof(ed->status), "New buffer: %.75s", ed->file_path);
    }
    editor_reset_vi_state(ed);
}

static void editor_save_file(ude_editor_window *ed)
{
    char error[UDE_ERROR_CAPACITY] = {0};
    if (ed->file_path[0] == '\0') {
        snprintf(ed->file_path, sizeof(ed->file_path), "/tmp/notes.txt");
    }
    if (ude_platform_write_file(ed->file_path, ed->buffer, ed->length, error, sizeof(error))) {
        ed->modified = false;
        snprintf(ed->status, sizeof(ed->status), "Saved %.60s (%u bytes)",
                 ed->file_path, (unsigned int)ed->length);
    } else {
        snprintf(ed->status, sizeof(ed->status), "Save failed: %.70s", error);
    }
}

static void editor_insert_char(ude_editor_window *ed, char ch)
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

static void editor_backspace(ude_editor_window *ed)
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

static void editor_delete_char(ude_editor_window *ed)
{
    if (ed->cursor >= ed->length || ed->length == 0) {
        return;
    }
    memmove(ed->buffer + ed->cursor, ed->buffer + ed->cursor + 1,
            ed->length - ed->cursor);
    ed->length--;
    ed->modified = true;
}

static void editor_move_vertical(ude_editor_window *ed, int delta_lines)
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

static void editor_copy_line(ude_editor_window *ed)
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

static void editor_paste(ude_editor_window *ed)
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

static bool editor_vi_command(void *context, const char *command, char *message, size_t capacity)
{
    ude_editor_window *ed = (ude_editor_window *)context;

    if (ed == NULL || command == NULL)
        return false;

    if (strcmp(command, "set vi") == 0) {
        vi_set_enabled(&ed->vi, true);
        return true;
    }
    if (strcmp(command, "set novi") == 0) {
        vi_set_enabled(&ed->vi, false);
        return true;
    }
    if (strcmp(command, "w") == 0) {
        editor_save_file(ed);
        snprintf(message, capacity, "%s", ed->status);
        return true;
    }
    if (strcmp(command, "wq") == 0 || strcmp(command, "x") == 0) {
        editor_save_file(ed);
        ed->vi_close_requested = true;
        snprintf(message, capacity, "Saved and closing");
        return true;
    }
    if (strcmp(command, "q") == 0) {
        if (ed->modified) {
            snprintf(message, capacity, "No write since last change (use :q!)");
            return true;
        }
        ed->vi_close_requested = true;
        snprintf(message, capacity, "Closing");
        return true;
    }
    if (strcmp(command, "q!") == 0) {
        ed->vi_close_requested = true;
        snprintf(message, capacity, "Discarded changes");
        return true;
    }
    snprintf(message, capacity, "Unknown command");
    return true;
}

static void editor_draw(ude_window *window, ude_framebuffer *framebuffer, ude_rect content_area, void *context)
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
        const char *label = editor_button_labels[i];
        if (i == EDITOR_BTN_VI)
            label = ed->vi.enabled ? "Vim On" : "Vim Off";
        ude_rect btn = editor_button_rect(content_area, i, label);
        ude_fb_fill_rect(framebuffer, btn,
                         i == EDITOR_BTN_VI && ed->vi.enabled ? (ude_color){42, 116, 176}
                                                              : (ude_color){214, 224, 236});
        ude_fb_draw_outline(framebuffer, btn, 1, (ude_color){120, 134, 152});
        ude_fb_draw_text(framebuffer, btn.x + 7,
                         btn.y + (btn.height - ude_font_text_height(1)) / 2, label,
                         i == EDITOR_BTN_VI && ed->vi.enabled ? (ude_color){248, 250, 252}
                                                              : (ude_color){24, 32, 44},
                         1, btn);
    }

    ude_fb_fill_rect(framebuffer, text_area, (ude_color){255, 255, 255});
    ude_fb_draw_outline(framebuffer, text_area, 1, (ude_color){180, 190, 204});

    editor_cursor_line_col(ed, &cur_line, &cur_col);
    visible_lines = text_area.height / EDITOR_LINE_HEIGHT;
    if (visible_lines < 1) {
        visible_lines = 1;
    }
    if (cur_line < ed->scroll_line) {
        if (ed->cursor_moved) {
            ed->scroll_line = cur_line;
        }
    } else if (cur_line >= ed->scroll_line + visible_lines) {
        if (ed->cursor_moved) {
            ed->scroll_line = cur_line - visible_lines + 1;
        }
    }
    ed->cursor_moved = false;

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

        if (line_index >= ed->scroll_line + visible_lines) {
            break;
        }
        if (pos >= ed->length) {
            break;
        }
        pos++;
        line_index++;
    }

    ude_fb_fill_rect(framebuffer, status_area, ed->vi.enabled ? (ude_color){212, 226, 244}
                                                              : (ude_color){228, 234, 242});
    {
        char vi_status[VI_COMMAND_CAPACITY + VI_MESSAGE_CAPACITY];
        vi_render_status(&ed->vi, vi_status, sizeof(vi_status));
        snprintf(footer, sizeof(footer), "Ln %d, Col %d  %s  |  %.24s  |  %.24s",
                 cur_line + 1, cur_col + 1, ed->modified ? "[Modified]" : "[Saved]",
                 vi_status, ed->status);
    }
    ude_fb_draw_text(framebuffer, status_area.x + 6, status_area.y + 6, footer,
                     (ude_color){40, 48, 60}, 1, status_area);

    if (ed->open_dialog_open) {
        ude_rect dlg = ude_rect_make(content_area.x + 24, content_area.y + 24,
                                     content_area.width - 48, content_area.height - 48);
        ude_rect hdr = ude_rect_make(dlg.x + 1, dlg.y + 1, dlg.width - 2, 22);
        ude_rect up_btn = ude_rect_make(dlg.x + dlg.width - 104, dlg.y + 3, 40, 18);
        ude_rect cancel_btn = ude_rect_make(dlg.x + dlg.width - 58, dlg.y + 3, 52, 18);
        ude_rect list = ude_rect_make(dlg.x + 6, dlg.y + 28, dlg.width - 12, dlg.height - 34);
        int row_h = 18;
        int max_rows = list.height / row_h;
        char hdr_text[UDE_PATH_CAPACITY + 16];

        ude_fb_fill_rect(framebuffer, dlg, (ude_color){242, 246, 252});
        ude_fb_draw_outline(framebuffer, dlg, 2, (ude_color){42, 116, 176});
        ude_fb_fill_rect(framebuffer, hdr, (ude_color){38, 58, 92});
        snprintf(hdr_text, sizeof(hdr_text), "Open: %s", ed->dialog_dir);
        ude_fb_draw_text(framebuffer, hdr.x + 6, hdr.y + 6, hdr_text, (ude_color){244, 248, 255},
                         1, ude_rect_make(hdr.x, hdr.y, hdr.width - 110, hdr.height));

        ude_fb_fill_rect(framebuffer, up_btn, (ude_color){214, 224, 236});
        ude_fb_draw_text(framebuffer, up_btn.x + 12, up_btn.y + 5, "Up", (ude_color){24, 30, 40},
                         1, up_btn);
        ude_fb_fill_rect(framebuffer, cancel_btn, (ude_color){214, 224, 236});
        ude_fb_draw_text(framebuffer, cancel_btn.x + 6, cancel_btn.y + 5, "Cancel",
                         (ude_color){24, 30, 40}, 1, cancel_btn);

        ude_fb_fill_rect(framebuffer, list, (ude_color){255, 255, 255});
        ude_fb_draw_outline(framebuffer, list, 1, (ude_color){160, 172, 188});

        for (int r = 0; r < max_rows; r++) {
            int idx = ed->dialog_scroll + r;
            ude_rect rbox;
            if (idx >= ed->dialog_entry_count) {
                break;
            }
            rbox = ude_rect_make(list.x + 2, list.y + r * row_h, list.width - 4, row_h);
            if (editor_dialog_entries[idx].is_directory) {
                char label[UDE_PATH_CAPACITY + 8];
                snprintf(label, sizeof(label), "[DIR] %s", editor_dialog_entries[idx].name);
                ude_fb_draw_text(framebuffer, rbox.x + 4, rbox.y + 4, label,
                                 (ude_color){30, 90, 160}, 1, rbox);
            } else {
                ude_fb_draw_text(framebuffer, rbox.x + 4, rbox.y + 4,
                                 editor_dialog_entries[idx].name, (ude_color){24, 30, 40}, 1, rbox);
            }
        }
    }

    if (ed->context_menu_open) {
        ude_rect mbox = ude_rect_make(ed->context_menu_x, ed->context_menu_y, 126,
                                      EDITOR_CONTEXT_ITEMS * 22 + 4);
        if (mbox.x + mbox.width > content_area.x + content_area.width) {
            mbox.x = content_area.x + content_area.width - mbox.width - 2;
        }
        if (mbox.y + mbox.height > content_area.y + content_area.height) {
            mbox.y = content_area.y + content_area.height - mbox.height - 2;
        }
        ude_fb_fill_rect(framebuffer, mbox, (ude_color){246, 248, 252});
        ude_fb_draw_outline(framebuffer, mbox, 1, (ude_color){60, 76, 98});
        for (int idx = 0; idx < EDITOR_CONTEXT_ITEMS; idx++) {
            ude_rect irec = ude_rect_make(mbox.x + 2, mbox.y + 2 + idx * 22, mbox.width - 4, 22);
            ude_fb_draw_text(framebuffer, irec.x + 8, irec.y + 6, editor_context_labels[idx],
                             (ude_color){24, 30, 42}, 1, irec);
        }
    }
}

static bool editor_event(ude_window *window, const ude_event *event, void *context)
{
    ude_editor_window *ed = (ude_editor_window *)context;
    ude_rect content_area;

    if (ed == NULL || event == NULL) {
        return false;
    }
    content_area = ude_wm_window_content_area(window);

    if (event->type == UDE_EVENT_MOUSE_WHEEL) {
        int delta = event->data.mouse.wheel * 3;
        if (ed->open_dialog_open) {
            ed->dialog_scroll += delta;
            if (ed->dialog_scroll < 0) {
                ed->dialog_scroll = 0;
            }
            if (ed->dialog_scroll >= ed->dialog_entry_count) {
                ed->dialog_scroll = ed->dialog_entry_count > 0 ? ed->dialog_entry_count - 1 : 0;
            }
            return true;
        }
        int total_lines = editor_total_lines(ed);
        ed->scroll_line += delta;
        if (ed->scroll_line < 0) {
            ed->scroll_line = 0;
        }
        if (ed->scroll_line >= total_lines) {
            ed->scroll_line = total_lines > 0 ? total_lines - 1 : 0;
        }
        return true;
    }

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_RIGHT) {
        ed->open_dialog_open = false;
        ed->context_menu_open = true;
        ed->context_menu_x = event->data.mouse.x;
        ed->context_menu_y = event->data.mouse.y;
        return true;
    }

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        int x = event->data.mouse.x;
        int y = event->data.mouse.y;
        ude_rect path_rect = editor_path_rect(content_area);

        if (ed->context_menu_open) {
            ude_rect mbox = ude_rect_make(ed->context_menu_x, ed->context_menu_y, 126,
                                          EDITOR_CONTEXT_ITEMS * 22 + 4);
            if (mbox.x + mbox.width > content_area.x + content_area.width) {
                mbox.x = content_area.x + content_area.width - mbox.width - 2;
            }
            if (mbox.y + mbox.height > content_area.y + content_area.height) {
                mbox.y = content_area.y + content_area.height - mbox.height - 2;
            }
            ed->context_menu_open = false;
            if (ude_rect_contains(mbox, x, y)) {
                int idx = (y - (mbox.y + 2)) / 22;
                if (idx == 0) {
                    editor_copy_line(ed);
                } else if (idx == 1) {
                    editor_paste(ed);
                } else if (idx == 2) {
                    editor_open_file_dialog(ed);
                } else if (idx == 3) {
                    editor_save_file(ed);
                } else if (idx == 4) {
                    ed->buffer[0] = '\0';
                    ed->length = 0;
                    ed->cursor = 0;
                    ed->modified = true;
                    editor_reset_vi_state(ed);
                    snprintf(ed->status, sizeof(ed->status), "Cleared buffer");
                }
            }
            return true;
        }

        if (ed->open_dialog_open) {
            ude_rect dlg = ude_rect_make(content_area.x + 24, content_area.y + 24,
                                         content_area.width - 48, content_area.height - 48);
            ude_rect up_btn = ude_rect_make(dlg.x + dlg.width - 104, dlg.y + 3, 40, 18);
            ude_rect cancel_btn = ude_rect_make(dlg.x + dlg.width - 58, dlg.y + 3, 52, 18);
            ude_rect list = ude_rect_make(dlg.x + 6, dlg.y + 28, dlg.width - 12, dlg.height - 34);
            if (ude_rect_contains(cancel_btn, x, y) || !ude_rect_contains(dlg, x, y)) {
                ed->open_dialog_open = false;
                return true;
            }
            if (ude_rect_contains(up_btn, x, y)) {
                char parent[UDE_PATH_CAPACITY];
                if (ude_platform_parent_path(ed->dialog_dir, parent, sizeof(parent))) {
                    editor_dialog_refresh(ed, parent);
                }
                return true;
            }
            if (ude_rect_contains(list, x, y)) {
                int row = (y - list.y) / 18;
                int idx = ed->dialog_scroll + row;
                if (idx >= 0 && idx < ed->dialog_entry_count) {
                    char target[UDE_PATH_CAPACITY];
                    if (ude_platform_join_path(target, sizeof(target), ed->dialog_dir,
                                               editor_dialog_entries[idx].name)) {
                        if (editor_dialog_entries[idx].is_directory) {
                            editor_dialog_refresh(ed, target);
                        } else {
                            ed->open_dialog_open = false;
                            editor_load_file(ed, target);
                        }
                    }
                }
                return true;
            }
            return true;
        }

        if (ude_rect_contains(path_rect, x, y)) {
            ed->editing_path = true;
            return true;
        }
        ed->editing_path = false;

        for (int i = 0; i < EDITOR_BTN_COUNT; i++) {
            const char *label = editor_button_labels[i];
            if (i == EDITOR_BTN_VI)
                label = ed->vi.enabled ? "Vi On" : "Vi Off";
            if (ude_rect_contains(editor_button_rect(content_area, i, label), x, y)) {
                if (i == EDITOR_BTN_NEW) {
                    ed->buffer[0] = '\0';
                    ed->length = 0;
                    ed->cursor = 0;
                    ed->scroll_line = 0;
                    ed->modified = false;
                    editor_reset_vi_state(ed);
                    snprintf(ed->file_path, sizeof(ed->file_path), "/tmp/notes.txt");
                    snprintf(ed->status, sizeof(ed->status), "New document");
                } else if (i == EDITOR_BTN_OPEN) {
                    editor_open_file_dialog(ed);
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
                    editor_reset_vi_state(ed);
                    snprintf(ed->status, sizeof(ed->status), "Cleared buffer");
                } else if (i == EDITOR_BTN_VI) {
                    vi_set_enabled(&ed->vi, !ed->vi.enabled);
                    snprintf(ed->status, sizeof(ed->status), "%s mode",
                             ed->vi.enabled ? "Vim" : "Conventional");
                }
                return true;
            }
        }

        {
            ude_rect text_area = ude_rect_make(content_area.x + 2,
                                               content_area.y + EDITOR_TOOLBAR_HEIGHT,
                                               content_area.width - 4,
                                               content_area.height - EDITOR_TOOLBAR_HEIGHT -
                                                   EDITOR_STATUS_HEIGHT);
            if (ude_rect_contains(text_area, x, y)) {
                int target_line = ed->scroll_line + (y - (text_area.y + 4)) / EDITOR_LINE_HEIGHT;
                int target_col = (x - (text_area.x + 6) + ude_font_advance(1) / 2) /
                                 ude_font_advance(1);
                int line = 0;
                size_t pos = 0;

                if (target_line < 0) {
                    target_line = 0;
                }
                if (target_col < 0) {
                    target_col = 0;
                }
                while (pos < ed->length && line < target_line) {
                    if (ed->buffer[pos] == '\n') {
                        line++;
                    }
                    pos++;
                }
                int col = 0;
                while (pos < ed->length && ed->buffer[pos] != '\n' && col < target_col) {
                    pos++;
                    col++;
                }
                ed->cursor = pos;
                ed->cursor_moved = true;
                return true;
            }
        }
        return true;
    }

    if (event->type != UDE_EVENT_KEY_DOWN) {
        return false;
    }

    if (ed->open_dialog_open) {
        if (event->data.key.keycode == UDE_KEY_ESCAPE) {
            ed->open_dialog_open = false;
        }
        return true;
    }

    ed->cursor_moved = true;

    if ((event->data.key.modifiers & (UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT)) ==
            (UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT) &&
        (event->data.key.character == 'v' || event->data.key.character == 'V')) {
        vi_set_enabled(&ed->vi, !ed->vi.enabled);
        snprintf(ed->status, sizeof(ed->status), "%s mode",
                 ed->vi.enabled ? "Vim" : "Conventional");
        return true;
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

    if (ed->vi.enabled) {
        vi_buffer vi_buffer_view;
        vi_buffer_view.data = ed->buffer;
        vi_buffer_view.capacity = sizeof(ed->buffer);
        vi_buffer_view.length = &ed->length;
        vi_buffer_view.cursor = &ed->cursor;
        vi_buffer_view.modified = &ed->modified;
        if (vi_handle_key(&ed->vi, &vi_buffer_view, event, ed, editor_vi_command)) {
            ed->cursor_moved = true;
            if (ed->vi_close_requested) {
                ed->vi_close_requested = false;
                if (ed->window != NULL && ed->window->manager != NULL)
                    ude_wm_close_window(ed->window->manager, ed->window);
            }
            return true;
        }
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

static void editor_close(ude_window *window, void *context)
{
    ude_editor_window *ed = (ude_editor_window *)context;
    (void)window;
    if (ed != NULL) {
        memset(ed, 0, sizeof(*ed));
    }
}

bool ude_editor_window_open(ude_window_manager *manager, const char *file_path)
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
    vi_init(&slot->vi, editor_vi_default_enabled);
    window = ude_wm_create_window(manager, "Unix - Editor",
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

void ude_editor_window_reset(void)
{
    memset(editor_windows, 0, sizeof(editor_windows));
}
