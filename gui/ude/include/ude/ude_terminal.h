/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_TERMINAL_H
#define UDE_TERMINAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ude/ude_event.h"
#include "ude/ude_platform.h"

#define UDE_TERMINAL_COLUMNS 80
#define UDE_TERMINAL_ROWS 24
#define UDE_TERMINAL_HISTORY_LINES 160
#define UDE_TERMINAL_STATUS_CAPACITY 128
#define UDE_TERMINAL_CMD_HISTORY_MAX 32

typedef struct ude_terminal {
    char lines[UDE_TERMINAL_HISTORY_LINES][UDE_TERMINAL_COLUMNS + 1];
    int first_line;
    int line_count;
    int cursor_column;
    int prompt_column;
    char input_line[UDE_TERMINAL_COLUMNS + 1];
    int input_length;
    int input_cursor;
    char cmd_history[UDE_TERMINAL_CMD_HISTORY_MAX][UDE_TERMINAL_COLUMNS + 1];
    int cmd_history_count;
    int cmd_history_index;
    char status[UDE_TERMINAL_STATUS_CAPACITY];
    ude_process process;
    bool process_started;
} ude_terminal;

bool ude_terminal_initialize(ude_terminal *terminal, const char *working_directory);
bool ude_terminal_start_shell(ude_terminal *terminal, const char *working_directory);
void ude_terminal_stop(ude_terminal *terminal);
int ude_terminal_pump(ude_terminal *terminal);
void ude_terminal_write(ude_terminal *terminal, const char *data, size_t length);
void ude_terminal_handle_key(ude_terminal *terminal, char character);
void ude_terminal_handle_key_event(ude_terminal *terminal, int keycode, char character,
                                   uint32_t modifiers);
const char *ude_terminal_autosuggestion(const ude_terminal *terminal);
void ude_terminal_send_line(ude_terminal *terminal);
void ude_terminal_send_text(ude_terminal *terminal, const char *text);
void ude_terminal_clear(ude_terminal *terminal);
bool ude_terminal_process_alive(ude_terminal *terminal);
const char *ude_terminal_line_at(ude_terminal *terminal, int line_index);
const char *ude_terminal_visible_line(ude_terminal *terminal, int visible_row);
int ude_terminal_append_line(ude_terminal *terminal);
char *ude_terminal_current_line(ude_terminal *terminal);

#endif
