/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_terminal.h"

#include <stdio.h>
#include <string.h>

static char *ude_terminal_line_by_index(ude_terminal *terminal, int line_index)
{
    int physical_index;

    if (terminal == NULL || line_index < 0 || line_index >= terminal->line_count)
        return NULL;

    physical_index = (terminal->first_line + line_index) % UDE_TERMINAL_HISTORY_LINES;
    return terminal->lines[physical_index];
}

int ude_terminal_append_line(ude_terminal *terminal)
{
    int physical_index;

    if (terminal == NULL)
        return -1;

    if (terminal->line_count < UDE_TERMINAL_HISTORY_LINES) {
        physical_index = (terminal->first_line + terminal->line_count) %
                         UDE_TERMINAL_HISTORY_LINES;
        terminal->line_count++;
    } else {
        physical_index = terminal->first_line;
        terminal->first_line = (terminal->first_line + 1) % UDE_TERMINAL_HISTORY_LINES;
    }

    memset(terminal->lines[physical_index], 0, sizeof(terminal->lines[physical_index]));
    terminal->cursor_column = 0;
    terminal->prompt_column = 0;
    return terminal->line_count - 1;
}

char *ude_terminal_current_line(ude_terminal *terminal)
{
    int physical_index;

    if (terminal == NULL || terminal->line_count == 0)
        return NULL;

    physical_index = (terminal->first_line + terminal->line_count - 1) %
                     UDE_TERMINAL_HISTORY_LINES;
    return terminal->lines[physical_index];
}

bool ude_terminal_initialize(ude_terminal *terminal, const char *working_directory)
{
    if (terminal == NULL)
        return false;

    memset(terminal, 0, sizeof(*terminal));
    terminal->process.input_descriptor = -1;
    terminal->process.output_descriptor = -1;

    if (ude_terminal_append_line(terminal) < 0)
        return false;

    if (!ude_terminal_start_shell(terminal, working_directory)) {
        snprintf(terminal->status, sizeof(terminal->status),
                 "Unable to start the login shell");
        return false;
    }

    snprintf(terminal->status, sizeof(terminal->status), "Shell started");
    return true;
}

bool ude_terminal_start_shell(ude_terminal *terminal, const char *working_directory)
{
    char error[UDE_ERROR_CAPACITY] = {0};

    if (terminal == NULL)
        return false;

    if (terminal->process_started) {
        snprintf(terminal->status, sizeof(terminal->status), "Shell is already running");
        return false;
    }

    if (!ude_platform_spawn_shell_pty(&terminal->process, working_directory, error,
                                     sizeof(error))) {
        snprintf(terminal->status, sizeof(terminal->status), "%.120s", error);
        return false;
    }

    terminal->process_started = true;
    return true;
}

void ude_terminal_stop(ude_terminal *terminal)
{
    if (terminal == NULL || !terminal->process_started)
        return;

    ude_platform_process_close(&terminal->process);
    terminal->process_started = false;
    snprintf(terminal->status, sizeof(terminal->status), "Shell exited");
}

void ude_terminal_write(ude_terminal *terminal, const char *data, size_t length)
{
    bool escape_sequence = false;
    bool escape_control = false;

    if (terminal == NULL || data == NULL)
        return;

    for (size_t index = 0; index < length; index++) {
        unsigned char character = (unsigned char)data[index];
        char *current_line;

        if (escape_control) {
            if (character == '[') {
                escape_sequence = true;
                escape_control = false;
            } else if (character == ']') {
                escape_sequence = true;
                escape_control = false;
            } else {
                escape_control = false;
            }
            continue;
        }

        if (escape_sequence) {
            if (character >= 0x40 && character <= 0x7E) {
                escape_sequence = false;
                if (character == 'J') {
                    terminal->first_line = 0;
                    terminal->line_count = 0;
                    ude_terminal_append_line(terminal);
                }
            }
            continue;
        }

        if (character == '\f') {
            terminal->first_line = 0;
            terminal->line_count = 0;
            ude_terminal_append_line(terminal);
            continue;
        }

        if (character == 0x1B) {
            escape_control = true;
            continue;
        }

        if (character == '\n') {
            ude_terminal_append_line(terminal);
            continue;
        }

        if (character == '\r') {
            terminal->cursor_column = 0;
            continue;
        }

        if (character == '\b') {
            if (terminal->cursor_column > 0)
                terminal->cursor_column--;
            current_line = ude_terminal_current_line(terminal);
            if (current_line != NULL)
                current_line[terminal->cursor_column] = '\0';
            continue;
        }

        if (character == '\t') {
            int spaces = 8 - (terminal->cursor_column % 8);
            for (int space = 0; space < spaces; space++) {
                current_line = ude_terminal_current_line(terminal);
                if (current_line != NULL &&
                    terminal->cursor_column < UDE_TERMINAL_COLUMNS) {
                    current_line[terminal->cursor_column] = ' ';
                    current_line[terminal->cursor_column + 1] = '\0';
                }
                terminal->cursor_column++;
            }
            if (terminal->cursor_column >= UDE_TERMINAL_COLUMNS)
                ude_terminal_append_line(terminal);
            continue;
        }

        if (character < 32 || character == 127)
            continue;

        if (terminal->cursor_column >= UDE_TERMINAL_COLUMNS)
            ude_terminal_append_line(terminal);

        current_line = ude_terminal_current_line(terminal);
        if (current_line == NULL)
            continue;

        current_line[terminal->cursor_column] = (char)character;
        terminal->cursor_column++;
        if (terminal->cursor_column < UDE_TERMINAL_COLUMNS)
            current_line[terminal->cursor_column] = '\0';
    }

    terminal->input_length = (int)strlen(terminal->input_line);
}

int ude_terminal_pump(ude_terminal *terminal)
{
    char buffer[512];
    int total_bytes = 0;
    int bytes_read;

    if (terminal == NULL || !terminal->process_started)
        return -1;

    for (;;) {
        bytes_read = ude_platform_process_read(&terminal->process, buffer, sizeof(buffer));
        if (bytes_read <= 0)
            break;

        ude_terminal_write(terminal, buffer, (size_t)bytes_read);
        terminal->prompt_column = terminal->cursor_column;
        total_bytes += bytes_read;
    }

    if (!ude_platform_process_alive(&terminal->process)) {
        if (terminal->process_started) {
            snprintf(terminal->status, sizeof(terminal->status), "Shell exited with status %d",
                     terminal->process.exit_status);
            terminal->process_started = false;
        }
    }

    return total_bytes;
}

bool ude_terminal_process_alive(ude_terminal *terminal)
{
    if (terminal == NULL || !terminal->process_started)
        return false;

    if (!ude_platform_process_alive(&terminal->process)) {
        snprintf(terminal->status, sizeof(terminal->status), "Shell exited with status %d",
                 terminal->process.exit_status);
        terminal->process_started = false;
        return false;
    }

    return true;
}

static void ude_terminal_push_history(ude_terminal *terminal, const char *cmd)
{
    if (terminal == NULL || cmd == NULL || cmd[0] == '\0')
        return;

    if (terminal->cmd_history_count > 0 &&
        strcmp(terminal->cmd_history[terminal->cmd_history_count - 1], cmd) == 0) {
        terminal->cmd_history_index = terminal->cmd_history_count;
        return;
    }

    if (terminal->cmd_history_count >= UDE_TERMINAL_CMD_HISTORY_MAX) {
        for (int i = 1; i < UDE_TERMINAL_CMD_HISTORY_MAX; i++) {
            memmove(terminal->cmd_history[i - 1], terminal->cmd_history[i],
                    sizeof(terminal->cmd_history[i]));
        }
        terminal->cmd_history_count = UDE_TERMINAL_CMD_HISTORY_MAX - 1;
    }

    snprintf(terminal->cmd_history[terminal->cmd_history_count],
             sizeof(terminal->cmd_history[terminal->cmd_history_count]), "%s", cmd);
    terminal->cmd_history_count++;
    terminal->cmd_history_index = terminal->cmd_history_count;
}

static void ude_terminal_redraw_input(ude_terminal *terminal)
{
    char *current_line = ude_terminal_current_line(terminal);
    int pcol;

    if (terminal == NULL || current_line == NULL)
        return;

    pcol = terminal->prompt_column;
    if (pcol < 0)
        pcol = 0;
    if (pcol > UDE_TERMINAL_COLUMNS)
        pcol = UDE_TERMINAL_COLUMNS;

    current_line[pcol] = '\0';
    for (int i = 0; i < terminal->input_length && pcol + i < UDE_TERMINAL_COLUMNS; i++) {
        current_line[pcol + i] = terminal->input_line[i];
        current_line[pcol + i + 1] = '\0';
    }
    if (terminal->input_cursor > terminal->input_length)
        terminal->input_cursor = terminal->input_length;
    if (terminal->input_cursor < 0)
        terminal->input_cursor = 0;

    terminal->cursor_column = pcol + terminal->input_cursor;
    if (terminal->cursor_column > UDE_TERMINAL_COLUMNS)
        terminal->cursor_column = UDE_TERMINAL_COLUMNS;
}

static void ude_terminal_tab_complete(ude_terminal *terminal)
{
    int start = terminal->input_cursor;
    int word_len;
    bool is_first_word = true;
    char prefix[UDE_PATH_CAPACITY];
    const char *search_dirs[2];
    int dir_count = 0;
    char dir_part[UDE_PATH_CAPACITY];
    const char *name_prefix;
    ude_directory_entry entries[UDE_DIRECTORY_ENTRY_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};
    char match_name[UDE_PATH_CAPACITY] = {0};
    bool match_is_dir = false;
    int match_count = 0;

    if (terminal == NULL)
        return;

    while (start > 0 && terminal->input_line[start - 1] != ' ')
        start--;
    for (int i = 0; i < start; i++) {
        if (terminal->input_line[i] != ' ') {
            is_first_word = false;
            break;
        }
    }

    word_len = terminal->input_cursor - start;
    if (word_len < 0 || word_len >= (int)sizeof(prefix))
        return;
    memcpy(prefix, terminal->input_line + start, (size_t)word_len);
    prefix[word_len] = '\0';

    if (is_first_word && strchr(prefix, '/') == NULL) {
        search_dirs[0] = "/bin";
        search_dirs[1] = "/usr/bin";
        dir_count = 2;
        dir_part[0] = '\0';
        name_prefix = prefix;
    } else {
        const char *slash = strrchr(prefix, '/');
        if (slash != NULL) {
            size_t dlen = (size_t)(slash - prefix);
            if (dlen == 0) {
                snprintf(dir_part, sizeof(dir_part), "/");
            } else {
                if (dlen >= sizeof(dir_part))
                    dlen = sizeof(dir_part) - 1U;
                memcpy(dir_part, prefix, dlen);
                dir_part[dlen] = '\0';
            }
            name_prefix = slash + 1;
        } else {
            dir_part[0] = '\0';
            name_prefix = prefix;
        }
        search_dirs[0] = dir_part[0] != '\0' ? dir_part : "/";
        dir_count = 1;
    }

    size_t nlen = strlen(name_prefix);
    for (int d = 0; d < dir_count; d++) {
        int count = ude_platform_list_directory(search_dirs[d], entries,
                                                UDE_DIRECTORY_ENTRY_CAPACITY, error, sizeof(error));
        if (count <= 0)
            continue;
        for (int i = 0; i < count; i++) {
            if (strcmp(entries[i].name, ".") == 0 || strcmp(entries[i].name, "..") == 0)
                continue;
            if (strncmp(entries[i].name, name_prefix, nlen) == 0) {
                if (match_count == 0) {
                    snprintf(match_name, sizeof(match_name), "%s", entries[i].name);
                    match_is_dir = entries[i].is_directory;
                } else {
                    int k = 0;
                    while (match_name[k] != '\0' && match_name[k] == entries[i].name[k])
                        k++;
                    match_name[k] = '\0';
                    match_is_dir = false;
                }
                match_count++;
            }
        }
    }

    if (match_count == 0 || match_name[0] == '\0')
        return;

    {
        char completed[UDE_PATH_CAPACITY];
        int add_len;
        int tail_len = terminal->input_length - terminal->input_cursor;

        if (dir_part[0] != '\0') {
            if (strcmp(dir_part, "/") == 0)
                snprintf(completed, sizeof(completed), "/%.250s", match_name);
            else
                snprintf(completed, sizeof(completed), "%.120s/%.120s", dir_part, match_name);
        } else {
            snprintf(completed, sizeof(completed), "%.255s", match_name);
        }
        if (match_count == 1) {
            size_t clen = strlen(completed);
            if (clen + 2 < sizeof(completed)) {
                completed[clen] = match_is_dir ? '/' : ' ';
                completed[clen + 1] = '\0';
            }
        }

        add_len = (int)strlen(completed);
        if (start + add_len + tail_len >= UDE_TERMINAL_COLUMNS)
            return;

        if (tail_len > 0) {
            memmove(terminal->input_line + start + add_len,
                    terminal->input_line + terminal->input_cursor, (size_t)tail_len + 1U);
        } else {
            terminal->input_line[start + add_len] = '\0';
        }
        memcpy(terminal->input_line + start, completed, (size_t)add_len);
        terminal->input_length = start + add_len + tail_len;
        terminal->input_cursor = start + add_len;
        ude_terminal_redraw_input(terminal);
    }
}

const char *ude_terminal_autosuggestion(const ude_terminal *terminal)
{
    size_t len;

    if (terminal == NULL || terminal->input_length <= 0)
        return "";

    len = (size_t)terminal->input_length;
    for (int i = terminal->cmd_history_count - 1; i >= 0; i--) {
        if (strncmp(terminal->cmd_history[i], terminal->input_line, len) == 0 &&
            terminal->cmd_history[i][len] != '\0') {
            return terminal->cmd_history[i] + len;
        }
    }
    return "";
}

void ude_terminal_send_line(ude_terminal *terminal)
{
    if (terminal == NULL || !terminal->process_started) {
        if (terminal != NULL)
            snprintf(terminal->status, sizeof(terminal->status), "Shell is not running");
        return;
    }

    if (terminal->input_length > 0) {
        ude_terminal_push_history(terminal, terminal->input_line);
        if (ude_platform_process_write(&terminal->process, terminal->input_line,
                                       (size_t)terminal->input_length) < 0) {
            snprintf(terminal->status, sizeof(terminal->status), "Unable to write to shell");
            return;
        }
    }

    if (ude_platform_process_write(&terminal->process, "\n", 1) < 0) {
        snprintf(terminal->status, sizeof(terminal->status), "Unable to write to shell");
        return;
    }

    terminal->input_line[0] = '\0';
    terminal->input_length = 0;
    terminal->input_cursor = 0;
    ude_terminal_append_line(terminal);
}

void ude_terminal_send_text(ude_terminal *terminal, const char *text)
{
    size_t length;

    if (terminal == NULL || text == NULL || !terminal->process_started)
        return;

    length = strlen(text);
    if (length == 0)
        return;

    if (ude_platform_process_write(&terminal->process, text, length) < 0) {
        snprintf(terminal->status, sizeof(terminal->status), "Unable to write to shell");
        return;
    }

    ude_terminal_write(terminal, text, length);
}

void ude_terminal_handle_key_event(ude_terminal *terminal, int keycode, char character,
                                   uint32_t modifiers)
{
    if (terminal == NULL)
        return;

    if ((modifiers & UDE_MODIFIER_CONTROL) != 0) {
        if (character == 'l' || character == 'L' || character == 0x0c) {
            ude_terminal_clear(terminal);
            return;
        }
        if (character == 'u' || character == 'U' || character == 0x15) {
            terminal->input_line[0] = '\0';
            terminal->input_length = 0;
            terminal->input_cursor = 0;
            ude_terminal_redraw_input(terminal);
            return;
        }
        if (character == 'w' || character == 'W' || character == 0x17) {
            int pos = terminal->input_cursor;
            while (pos > 0 && terminal->input_line[pos - 1] == ' ')
                pos--;
            while (pos > 0 && terminal->input_line[pos - 1] != ' ')
                pos--;
            if (pos < terminal->input_cursor) {
                int removed = terminal->input_cursor - pos;
                memmove(terminal->input_line + pos, terminal->input_line + terminal->input_cursor,
                        (size_t)(terminal->input_length - terminal->input_cursor) + 1U);
                terminal->input_length -= removed;
                terminal->input_cursor = pos;
                ude_terminal_redraw_input(terminal);
            }
            return;
        }
        if (character == 'a' || character == 'A' || character == 0x01) {
            terminal->input_cursor = 0;
            ude_terminal_redraw_input(terminal);
            return;
        }
        if (character == 'e' || character == 'E' || character == 0x05) {
            terminal->input_cursor = terminal->input_length;
            ude_terminal_redraw_input(terminal);
            return;
        }
        if (character == 'c' || character == 'C' || character == 0x03) {
            if (terminal->input_length > 0) {
                ude_clipboard_set(terminal->input_line);
                snprintf(terminal->status, sizeof(terminal->status), "Copied command");
            } else if (terminal->process_started) {
                char sig = 0x03;
                ude_platform_process_write(&terminal->process, &sig, 1);
            }
            return;
        }
        if (character == 'v' || character == 'V' || character == 0x16) {
            const char *clip = ude_clipboard_get();
            for (size_t i = 0; clip[i] != '\0' && clip[i] != '\n' && clip[i] != '\r'; i++) {
                if (clip[i] >= 32 && clip[i] <= 126 &&
                    terminal->input_length + 1 < UDE_TERMINAL_COLUMNS) {
                    memmove(terminal->input_line + terminal->input_cursor + 1,
                            terminal->input_line + terminal->input_cursor,
                            (size_t)(terminal->input_length - terminal->input_cursor) + 1U);
                    terminal->input_line[terminal->input_cursor++] = clip[i];
                    terminal->input_length++;
                }
            }
            ude_terminal_redraw_input(terminal);
            return;
        }
    }

    if (keycode == UDE_KEY_UP) {
        if (terminal->cmd_history_count > 0 && terminal->cmd_history_index > 0) {
            terminal->cmd_history_index--;
            snprintf(terminal->input_line, sizeof(terminal->input_line), "%s",
                     terminal->cmd_history[terminal->cmd_history_index]);
            terminal->input_length = (int)strlen(terminal->input_line);
            terminal->input_cursor = terminal->input_length;
            ude_terminal_redraw_input(terminal);
        }
        return;
    }

    if (keycode == UDE_KEY_DOWN) {
        if (terminal->cmd_history_index < terminal->cmd_history_count) {
            terminal->cmd_history_index++;
            if (terminal->cmd_history_index < terminal->cmd_history_count) {
                snprintf(terminal->input_line, sizeof(terminal->input_line), "%s",
                         terminal->cmd_history[terminal->cmd_history_index]);
            } else {
                terminal->input_line[0] = '\0';
            }
            terminal->input_length = (int)strlen(terminal->input_line);
            terminal->input_cursor = terminal->input_length;
            ude_terminal_redraw_input(terminal);
        }
        return;
    }

    if (keycode == UDE_KEY_LEFT) {
        if (terminal->input_cursor > 0) {
            terminal->input_cursor--;
            ude_terminal_redraw_input(terminal);
        }
        return;
    }

    if (keycode == UDE_KEY_RIGHT) {
        if (terminal->input_cursor < terminal->input_length) {
            terminal->input_cursor++;
            ude_terminal_redraw_input(terminal);
        } else {
            const char *suggest = ude_terminal_autosuggestion(terminal);
            if (suggest[0] != '\0') {
                size_t slen = strlen(suggest);
                if (terminal->input_length + (int)slen < UDE_TERMINAL_COLUMNS) {
                    memcpy(terminal->input_line + terminal->input_length, suggest, slen + 1U);
                    terminal->input_length += (int)slen;
                    terminal->input_cursor = terminal->input_length;
                    ude_terminal_redraw_input(terminal);
                }
            }
        }
        return;
    }

    if (keycode == UDE_KEY_HOME) {
        terminal->input_cursor = 0;
        ude_terminal_redraw_input(terminal);
        return;
    }

    if (keycode == UDE_KEY_END) {
        terminal->input_cursor = terminal->input_length;
        ude_terminal_redraw_input(terminal);
        return;
    }

    if (keycode == UDE_KEY_TAB || character == '\t') {
        ude_terminal_tab_complete(terminal);
        return;
    }

    if (keycode == UDE_KEY_ENTER || character == '\r' || character == '\n') {
        ude_terminal_write(terminal, "\n", 1);
        ude_terminal_send_line(terminal);
        return;
    }

    if (keycode == UDE_KEY_BACKSPACE || character == 127 || character == '\b') {
        if (terminal->input_cursor <= 0)
            return;

        memmove(terminal->input_line + terminal->input_cursor - 1,
                terminal->input_line + terminal->input_cursor,
                (size_t)(terminal->input_length - terminal->input_cursor) + 1U);
        terminal->input_cursor--;
        terminal->input_length--;
        ude_terminal_redraw_input(terminal);
        return;
    }

    if (character < 32 || character > 126)
        return;

    if (terminal->input_length + 1 >= (int)sizeof(terminal->input_line))
        return;

    memmove(terminal->input_line + terminal->input_cursor + 1,
            terminal->input_line + terminal->input_cursor,
            (size_t)(terminal->input_length - terminal->input_cursor) + 1U);
    terminal->input_line[terminal->input_cursor] = character;
    terminal->input_cursor++;
    terminal->input_length++;
    ude_terminal_redraw_input(terminal);
}

void ude_terminal_handle_key(ude_terminal *terminal, char character)
{
    ude_terminal_handle_key_event(terminal, 0, character, 0);
}

void ude_terminal_clear(ude_terminal *terminal)
{
    if (terminal == NULL)
        return;

    memset(terminal->lines, 0, sizeof(terminal->lines));
    terminal->first_line = 0;
    terminal->line_count = 0;
    terminal->cursor_column = 0;
    terminal->prompt_column = 0;
    terminal->input_line[0] = '\0';
    terminal->input_length = 0;
    terminal->input_cursor = 0;
    ude_terminal_append_line(terminal);
}

const char *ude_terminal_line_at(ude_terminal *terminal, int line_index)
{
    char *line = ude_terminal_line_by_index(terminal, line_index);

    return line != NULL ? line : "";
}

const char *ude_terminal_visible_line(ude_terminal *terminal, int visible_row)
{
    int line_index;

    if (terminal == NULL || visible_row < 0 || visible_row >= UDE_TERMINAL_ROWS)
        return "";

    line_index = terminal->line_count - UDE_TERMINAL_ROWS + visible_row;
    return ude_terminal_line_at(terminal, line_index);
}
