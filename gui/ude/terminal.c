/* ReUnix project code; not part of original Research Unix V7. */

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

    if (!ude_platform_spawn_shell(&terminal->process, working_directory, error, sizeof(error))) {
        snprintf(terminal->status, sizeof(terminal->status), "%s", error);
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

void ude_terminal_send_line(ude_terminal *terminal)
{
    if (terminal == NULL || !terminal->process_started) {
        if (terminal != NULL)
            snprintf(terminal->status, sizeof(terminal->status), "Shell is not running");
        return;
    }

    if (terminal->input_length > 0) {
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

void ude_terminal_handle_key(ude_terminal *terminal, char character)
{
    if (terminal == NULL)
        return;

    if (character == '\r' || character == '\n') {
        ude_terminal_write(terminal, "\n", 1);
        ude_terminal_send_line(terminal);
        return;
    }

    if (character == 127 || character == '\b') {
        if (terminal->input_length <= 0)
            return;

        terminal->input_length--;
        terminal->input_line[terminal->input_length] = '\0';

        terminal->cursor_column = 0;
        char *current_line = ude_terminal_current_line(terminal);
        if (current_line != NULL)
            current_line[0] = '\0';
        ude_terminal_write(terminal, terminal->input_line, (size_t)terminal->input_length);
        return;
    }

    if (character < 32 || character > 126)
        return;

    if (terminal->input_length + 1 >= (int)sizeof(terminal->input_line))
        return;

    terminal->input_line[terminal->input_length++] = character;
    terminal->input_line[terminal->input_length] = '\0';
    ude_terminal_write(terminal, &character, 1);
}

void ude_terminal_clear(ude_terminal *terminal)
{
    if (terminal == NULL)
        return;

    memset(terminal->lines, 0, sizeof(terminal->lines));
    terminal->first_line = 0;
    terminal->line_count = 0;
    terminal->cursor_column = 0;
    terminal->input_line[0] = '\0';
    terminal->input_length = 0;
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
