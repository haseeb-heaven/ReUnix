/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/vi_mode.h"

#include <stdio.h>
#include <string.h>

static size_t doc_length(const vi_buffer *buffer)
{
    return buffer != NULL && buffer->length != NULL ? *buffer->length : 0;
}

static size_t doc_cursor(const vi_buffer *buffer)
{
    return buffer != NULL && buffer->cursor != NULL ? *buffer->cursor : 0;
}

static void doc_set_cursor(vi_buffer *buffer, size_t cursor)
{
    size_t length = doc_length(buffer);

    if (cursor > length)
        cursor = length;
    *buffer->cursor = cursor;
}

static size_t line_start(const vi_buffer *buffer, size_t position)
{
    size_t length = doc_length(buffer);

    if (position > length)
        position = length;
    while (position > 0 && buffer->data[position - 1] != '\n')
        position--;
    return position;
}

static size_t line_end(const vi_buffer *buffer, size_t position)
{
    size_t length = doc_length(buffer);

    if (position > length)
        position = length;
    while (position < length && buffer->data[position] != '\n')
        position++;
    return position;
}

static void clamp_cursor(vi_buffer *buffer)
{
    size_t length = doc_length(buffer);
    size_t cursor = doc_cursor(buffer);

    if (cursor > length)
        cursor = length;
    if (cursor > 0 && cursor == length && length > 0 && buffer->data[length - 1] == '\n')
        cursor = length - 1;
    *buffer->cursor = cursor;
}

static void set_message(vi_state *state, const char *message)
{
    if (state == NULL)
        return;
    snprintf(state->message, sizeof(state->message), "%s", message != NULL ? message : "");
}

static void snapshot_save(vi_state *state, const vi_buffer *buffer)
{
    size_t length = doc_length(buffer);
    size_t slot;

    if (state == NULL || buffer == NULL || length > VI_UNDO_CAPACITY)
        return;

    if (state->undo_count == 0) {
        state->undo_count = 1;
        state->undo_index = 0;
    } else if (state->undo_index + 1 < state->undo_count) {
        state->undo_count = state->undo_index + 1;
    }

    if (state->undo_count >= VI_UNDO_DEPTH) {
        memmove(state->undo_data[0], state->undo_data[1],
                sizeof(state->undo_data[0]) * (VI_UNDO_DEPTH - 1));
        memmove(state->undo_length, state->undo_length + 1,
                sizeof(state->undo_length[0]) * (VI_UNDO_DEPTH - 1));
        memmove(state->undo_cursor, state->undo_cursor + 1,
                sizeof(state->undo_cursor[0]) * (VI_UNDO_DEPTH - 1));
        state->undo_count = VI_UNDO_DEPTH - 1;
        state->undo_index = state->undo_count - 1;
    }

    slot = (size_t)state->undo_count;
    if (length > 0)
        memcpy(state->undo_data[slot], buffer->data, length);
    state->undo_length[slot] = length;
    state->undo_cursor[slot] = doc_cursor(buffer);
    state->undo_count++;
    state->undo_index = state->undo_count - 1;
}

static void snapshot_restore(vi_state *state, vi_buffer *buffer, int index)
{
    size_t length = state->undo_length[index];

    if (length > buffer->capacity)
        length = buffer->capacity;
    if (length > 0)
        memcpy(buffer->data, state->undo_data[index], length);
    *buffer->length = length;
    *buffer->cursor = state->undo_cursor[index] > length ? length : state->undo_cursor[index];
    if (buffer->modified != NULL)
        *buffer->modified = true;
}

static void ensure_initial_snapshot(vi_state *state, const vi_buffer *buffer)
{
    if (state->undo_count == 0)
        snapshot_save(state, buffer);
}

static void doc_insert(vi_buffer *buffer, size_t position, const char *text, size_t length)
{
    size_t current = doc_length(buffer);
    size_t capacity = buffer->capacity > 0 ? buffer->capacity - 1U : 0;

    if (length == 0 || capacity == 0)
        return;
    if (position > current)
        position = current;
    if (current + length > capacity)
        length = capacity - current;
    if (length == 0)
        return;

    memmove(buffer->data + position + length, buffer->data + position, current - position);
    memcpy(buffer->data + position, text, length);
    *buffer->length = current + length;
    buffer->data[*buffer->length] = '\0';
    if (buffer->modified != NULL)
        *buffer->modified = true;
}

static void doc_delete(vi_buffer *buffer, size_t start, size_t end)
{
    size_t length = doc_length(buffer);

    if (start > end)
        return;
    if (start > length)
        start = length;
    if (end > length)
        end = length;
    if (start == end)
        return;

    memmove(buffer->data + start, buffer->data + end, length - end);
    *buffer->length = length - (end - start);
    buffer->data[*buffer->length] = '\0';
    if (*buffer->cursor > *buffer->length)
        *buffer->cursor = *buffer->length;
    if (buffer->modified != NULL)
        *buffer->modified = true;
}

static void move_vertical(vi_buffer *buffer, int delta)
{
    size_t cursor = doc_cursor(buffer);
    size_t start;
    size_t column;

    if (delta == 0)
        return;
    start = line_start(buffer, cursor);
    column = cursor - start;

    if (delta < 0) {
        for (int steps = 0; steps < -delta; steps++) {
            size_t previous_end;
            size_t previous_start;
            if (start == 0)
                break;
            previous_end = start - 1;
            previous_start = line_start(buffer, previous_end);
            start = previous_start;
            column = column < previous_end - previous_start ? column
                                                            : previous_end - previous_start;
        }
        doc_set_cursor(buffer, start + column);
    } else {
        for (int steps = 0; steps < delta; steps++) {
            size_t current_end = line_end(buffer, start);
            size_t next_start;
            size_t next_end;
            if (current_end >= doc_length(buffer))
                break;
            next_start = current_end + 1;
            next_end = line_end(buffer, next_start);
            start = next_start;
            column = column < next_end - next_start ? column : next_end - next_start;
        }
        doc_set_cursor(buffer, start + column);
    }
}

static void move_word(vi_buffer *buffer, int direction)
{
    size_t cursor = doc_cursor(buffer);
    size_t length = doc_length(buffer);

    if (direction > 0) {
        while (cursor < length && buffer->data[cursor] != ' ' && buffer->data[cursor] != '\n' &&
               buffer->data[cursor] != '\t')
            cursor++;
        while (cursor < length && (buffer->data[cursor] == ' ' || buffer->data[cursor] == '\n' ||
                                   buffer->data[cursor] == '\t'))
            cursor++;
    } else {
        while (cursor > 0 && (buffer->data[cursor - 1] == ' ' || buffer->data[cursor - 1] == '\n' ||
                              buffer->data[cursor - 1] == '\t'))
            cursor--;
        while (cursor > 0 && buffer->data[cursor - 1] != ' ' && buffer->data[cursor - 1] != '\n' &&
               buffer->data[cursor - 1] != '\t')
            cursor--;
    }
    doc_set_cursor(buffer, cursor);
}

static size_t line_count_between(const vi_buffer *buffer, size_t start, int lines)
{
    size_t position = line_start(buffer, start);
    size_t length = doc_length(buffer);

    for (int line = 0; line < lines && position < length; line++) {
        size_t end = line_end(buffer, position);
        if (end >= length)
            return length;
        position = end + 1;
    }
    return position;
}

static void delete_lines(vi_state *state, vi_buffer *buffer, int lines)
{
    size_t start = line_start(buffer, doc_cursor(buffer));
    size_t end = line_count_between(buffer, start, lines);

    if (end <= start)
        return;
    state->yank_length = end - start < VI_REGISTER_CAPACITY ? end - start : VI_REGISTER_CAPACITY;
    memcpy(state->yank, buffer->data + start, state->yank_length);
    state->yank_linewise = true;
    doc_delete(buffer, start, end);
    doc_set_cursor(buffer, start);
    clamp_cursor(buffer);
}

static void yank_lines(vi_state *state, vi_buffer *buffer, int lines)
{
    size_t start = line_start(buffer, doc_cursor(buffer));
    size_t end = line_count_between(buffer, start, lines);

    if (end <= start)
        return;
    state->yank_length = end - start < VI_REGISTER_CAPACITY ? end - start : VI_REGISTER_CAPACITY;
    memcpy(state->yank, buffer->data + start, state->yank_length);
    state->yank_linewise = true;
    set_message(state, "Yanked line(s)");
}

static void delete_characters(vi_state *state, vi_buffer *buffer, int count)
{
    size_t cursor = doc_cursor(buffer);
    size_t end = cursor;

    while (end < doc_length(buffer) && end - cursor < (size_t)count &&
           buffer->data[end] != '\n')
        end++;
    if (end == cursor)
        return;
    state->yank_length = end - cursor < VI_REGISTER_CAPACITY ? end - cursor : VI_REGISTER_CAPACITY;
    memcpy(state->yank, buffer->data + cursor, state->yank_length);
    state->yank_linewise = false;
    doc_delete(buffer, cursor, end);
    clamp_cursor(buffer);
}

static void paste_register(vi_state *state, vi_buffer *buffer, int count, bool before)
{
    size_t cursor = doc_cursor(buffer);

    if (state->yank_length == 0)
        return;

    for (int repeat = 0; repeat < count; repeat++) {
        if (state->yank_linewise) {
            size_t pos;
            if (before) {
                pos = line_start(buffer, cursor);
                doc_insert(buffer, pos, state->yank, state->yank_length);
                if (state->yank[state->yank_length - 1] != '\n')
                    doc_insert(buffer, pos + state->yank_length, "\n", 1);
            } else {
                pos = line_end(buffer, cursor);
                if (pos < doc_length(buffer))
                    pos++;
                if (pos > 0 && pos <= doc_length(buffer) && buffer->data[pos - 1] != '\n')
                    doc_insert(buffer, pos, "\n", 1);
                doc_insert(buffer, pos, state->yank, state->yank_length);
            }
            cursor = pos;
        } else {
            size_t insert_at = (!before && cursor < doc_length(buffer)) ? cursor + 1 : cursor;
            doc_insert(buffer, insert_at, state->yank, state->yank_length);
            cursor = insert_at + state->yank_length - 1;
        }
    }
    doc_set_cursor(buffer, cursor);
    clamp_cursor(buffer);
}

static size_t first_non_blank(const vi_buffer *buffer, size_t position)
{
    size_t start = line_start(buffer, position);
    size_t end = line_end(buffer, start);
    while (start < end && (buffer->data[start] == ' ' || buffer->data[start] == '\t'))
        start++;
    return start;
}

static size_t word_end_forward(const vi_buffer *buffer, size_t cursor)
{
    size_t len = doc_length(buffer);
    if (cursor + 1 < len)
        cursor++;
    while (cursor < len && (buffer->data[cursor] == ' ' || buffer->data[cursor] == '\n' ||
                            buffer->data[cursor] == '\t'))
        cursor++;
    while (cursor + 1 < len && buffer->data[cursor + 1] != ' ' &&
           buffer->data[cursor + 1] != '\n' && buffer->data[cursor + 1] != '\t')
        cursor++;
    return cursor;
}

static void jump_to_line(vi_buffer *buffer, int one_based_line)
{
    size_t pos = 0;
    size_t len = doc_length(buffer);
    if (one_based_line <= 0) {
        pos = len > 0 ? line_start(buffer, len - 1) : 0;
    } else {
        for (int line = 1; line < one_based_line && pos < len; line++) {
            size_t end = line_end(buffer, pos);
            if (end >= len)
                break;
            pos = end + 1;
        }
    }
    doc_set_cursor(buffer, pos);
    clamp_cursor(buffer);
}

static void indent_lines(vi_buffer *buffer, int count, bool indent)
{
    size_t pos = line_start(buffer, doc_cursor(buffer));
    for (int i = 0; i < count && pos <= doc_length(buffer); i++) {
        size_t ls = line_start(buffer, pos);
        if (indent) {
            doc_insert(buffer, ls, "    ", 4);
        } else {
            size_t remove = 0;
            while (remove < 4 && ls + remove < doc_length(buffer) &&
                   buffer->data[ls + remove] == ' ')
                remove++;
            if (remove > 0)
                doc_delete(buffer, ls, ls + remove);
        }
        size_t le = line_end(buffer, ls);
        if (le >= doc_length(buffer))
            break;
        pos = le + 1;
    }
    clamp_cursor(buffer);
}

static void jump_matching_bracket(vi_buffer *buffer)
{
    size_t cursor = doc_cursor(buffer);
    size_t len = doc_length(buffer);
    char ch;
    char open_ch = 0;
    char close_ch = 0;
    int dir = 0;
    int depth = 0;

    if (cursor >= len)
        return;
    ch = buffer->data[cursor];
    if (ch == '(' || ch == '[' || ch == '{') {
        open_ch = ch;
        close_ch = (ch == '(') ? ')' : (ch == '[' ? ']' : '}');
        dir = 1;
    } else if (ch == ')' || ch == ']' || ch == '}') {
        close_ch = ch;
        open_ch = (ch == ')') ? '(' : (ch == ']' ? '[' : '{');
        dir = -1;
    } else {
        return;
    }
    for (size_t pos = cursor;;) {
        char cur = buffer->data[pos];
        if (dir > 0) {
            if (cur == open_ch) depth++;
            else if (cur == close_ch) depth--;
            if (depth == 0) {
                doc_set_cursor(buffer, pos);
                return;
            }
            if (pos + 1 >= len) break;
            pos++;
        } else {
            if (cur == close_ch) depth++;
            else if (cur == open_ch) depth--;
            if (depth == 0) {
                doc_set_cursor(buffer, pos);
                return;
            }
            if (pos == 0) break;
            pos--;
        }
    }
}

static bool search_from(vi_state *state, vi_buffer *buffer, const char *query, bool forward)
{
    (void)state;
    size_t cursor = doc_cursor(buffer);
    size_t length = doc_length(buffer);
    size_t query_length;

    if (query == NULL || query[0] == '\0')
        return false;
    query_length = strlen(query);

    if (forward) {
        for (size_t position = cursor + 1; position + query_length <= length; position++) {
            if (memcmp(buffer->data + position, query, query_length) == 0) {
                doc_set_cursor(buffer, position);
                return true;
            }
        }
        for (size_t position = 0; position + query_length <= cursor; position++) {
            if (memcmp(buffer->data + position, query, query_length) == 0) {
                doc_set_cursor(buffer, position);
                return true;
            }
        }
    } else {
        for (size_t position = cursor; position > 0; position--) {
            size_t candidate = position - 1;
            if (candidate + query_length <= length &&
                memcmp(buffer->data + candidate, query, query_length) == 0) {
                doc_set_cursor(buffer, candidate);
                return true;
            }
        }
    }
    return false;
}

static void begin_insert(vi_state *state, vi_buffer *buffer, size_t position)
{
    ensure_initial_snapshot(state, buffer);
    doc_set_cursor(buffer, position);
    state->mode = VI_MODE_INSERT;
    state->insert_changed = false;
    state->pending_length = 0;
    state->count = 0;
}

static int effective_count(const vi_state *state)
{
    return state->count > 0 ? state->count : 1;
}

static void finish_insert(vi_state *state, vi_buffer *buffer)
{
    if (state->insert_changed)
        snapshot_save(state, buffer);
    state->insert_changed = false;
    state->mode = VI_MODE_NORMAL;
    state->pending_length = 0;
    state->count = 0;
    clamp_cursor(buffer);
}

static bool handle_insert(vi_state *state, vi_buffer *buffer, const ude_event *event)
{
    int key = event->data.key.keycode;
    char character = event->data.key.character;
    size_t cursor = doc_cursor(buffer);

    if (state->search_prompt)
        return false;

    if (key == UDE_KEY_ESCAPE) {
        finish_insert(state, buffer);
        set_message(state, "-- INSERT -- ended");
        return true;
    }
    if (key == UDE_KEY_BACKSPACE) {
        if (cursor > 0) {
            doc_delete(buffer, cursor - 1, cursor);
            doc_set_cursor(buffer, cursor - 1);
            state->insert_changed = true;
        }
        return true;
    }
    if (key == UDE_KEY_DELETE) {
        if (cursor < doc_length(buffer)) {
            doc_delete(buffer, cursor, cursor + 1);
            state->insert_changed = true;
        }
        return true;
    }
    if (key == UDE_KEY_ENTER) {
        doc_insert(buffer, cursor, "\n", 1);
        doc_set_cursor(buffer, cursor + 1);
        state->insert_changed = true;
        return true;
    }
    if (key == UDE_KEY_LEFT) {
        if (cursor > 0)
            doc_set_cursor(buffer, cursor - 1);
        return true;
    }
    if (key == UDE_KEY_RIGHT) {
        if (cursor < doc_length(buffer))
            doc_set_cursor(buffer, cursor + 1);
        return true;
    }
    if (key == UDE_KEY_UP) {
        move_vertical(buffer, -1);
        return true;
    }
    if (key == UDE_KEY_DOWN) {
        move_vertical(buffer, 1);
        return true;
    }
    if (key == UDE_KEY_TAB) {
        doc_insert(buffer, cursor, "  ", 2);
        doc_set_cursor(buffer, cursor + 2);
        state->insert_changed = true;
        return true;
    }
    if ((unsigned char)character >= 0x20 && (unsigned char)character < 0x7f) {
        doc_insert(buffer, cursor, &character, 1);
        doc_set_cursor(buffer, cursor + 1);
        state->insert_changed = true;
        return true;
    }
    return true;
}

static bool execute_command(vi_state *state, vi_buffer *buffer, void *context,
                            vi_command_callback callback)
{
    char message[VI_MESSAGE_CAPACITY] = {0};
    char command[VI_COMMAND_CAPACITY];
    size_t cursor = 0;
    bool recognized = false;

    snprintf(command, sizeof(command), "%s", state->command);
    state->command_length = 0;
    state->command[0] = '\0';
    state->mode = VI_MODE_NORMAL;
    state->pending_length = 0;
    state->count = 0;

    if (command[0] == '\0')
        return true;

    if (strcmp(command, "noh") == 0 || strcmp(command, "nohlsearch") == 0) {
        set_message(state, "Search highlight cleared");
        return true;
    }
    if (strncmp(command, "set ", 4) == 0) {
        if (callback != NULL && callback(context, command, message, sizeof(message))) {
            set_message(state, message);
            return true;
        }
        set_message(state, "Unknown option");
        return true;
    }
    if (command[0] >= '0' && command[0] <= '9') {
        long line_number = 0;
        bool valid = true;
        for (size_t index = 0; command[index] != '\0'; index++) {
            if (command[index] < '0' || command[index] > '9') {
                valid = false;
                break;
            }
            line_number = line_number * 10 + (command[index] - '0');
        }
        if (valid && line_number > 0) {
            size_t position = 0;
            for (long line = 1; line < line_number && position < doc_length(buffer); line++) {
                size_t end = line_end(buffer, position);
                if (end >= doc_length(buffer))
                    break;
                position = end + 1;
            }
            doc_set_cursor(buffer, position);
            clamp_cursor(buffer);
            set_message(state, "Moved to line");
        } else {
            set_message(state, "Invalid line number");
        }
        return true;
    }

    for (size_t index = 0; command[index] != '\0'; index++) {
        if (command[index] == 'w' || command[index] == 'q' || command[index] == 'x') {
            recognized = true;
            cursor = index;
            break;
        }
    }
    if (!recognized) {
        set_message(state, "Unknown command");
        return true;
    }
    (void)cursor;

    if (callback != NULL && callback(context, command, message, sizeof(message))) {
        set_message(state, message);
        return true;
    }
    set_message(state, "Command failed");
    return true;
}

static void start_search(vi_state *state)
{
    state->mode = VI_MODE_COMMAND;
    state->search_prompt = true;
    state->search_length = 0;
    state->search[0] = '\0';
    state->command_length = 0;
    state->command[0] = '\0';
    set_message(state, "Search: /");
}

static void finish_search(vi_state *state, vi_buffer *buffer)
{
    snprintf(state->last_search, sizeof(state->last_search), "%s", state->search);
    if (!search_from(state, buffer, state->search, true))
        set_message(state, "Pattern not found");
    else
        set_message(state, "Search wrapped");
    state->search_prompt = false;
    state->search_length = 0;
    state->search[0] = '\0';
    state->mode = VI_MODE_NORMAL;
}

static bool handle_search_key(vi_state *state, vi_buffer *buffer, const ude_event *event)
{
    int key = event->data.key.keycode;
    char character = event->data.key.character;

    if (key == UDE_KEY_ESCAPE) {
        state->search_prompt = false;
        state->mode = VI_MODE_NORMAL;
        state->search_length = 0;
        state->search[0] = '\0';
        set_message(state, "");
        return true;
    }
    if (key == UDE_KEY_BACKSPACE) {
        if (state->search_length > 0) {
            state->search_length--;
            state->search[state->search_length] = '\0';
        }
        return true;
    }
    if (key == UDE_KEY_ENTER) {
        finish_search(state, buffer);
        return true;
    }
    if ((unsigned char)character >= 0x20 && (unsigned char)character < 0x7f &&
        state->search_length + 1 < sizeof(state->search)) {
        state->search[state->search_length++] = character;
        state->search[state->search_length] = '\0';
        return true;
    }
    return true;
}

static bool handle_command_key(vi_state *state, vi_buffer *buffer, const ude_event *event,
                               void *context, vi_command_callback callback)
{
    (void)context;
    (void)callback;
    int key = event->data.key.keycode;
    char character = event->data.key.character;

    if (key == UDE_KEY_ESCAPE) {
        state->mode = VI_MODE_NORMAL;
        state->command_length = 0;
        state->command[0] = '\0';
        state->search_prompt = false;
        set_message(state, "");
        return true;
    }
    if (key == UDE_KEY_BACKSPACE) {
        if (state->command_length > 0) {
            state->command_length--;
            state->command[state->command_length] = '\0';
        }
        return true;
    }
    if (key == UDE_KEY_ENTER) {
        if (state->search_prompt)
            finish_search(state, buffer);
        else
            execute_command(state, buffer, context, callback);
        return true;
    }
    if ((unsigned char)character >= 0x20 && (unsigned char)character < 0x7f &&
        state->command_length + 1 < sizeof(state->command)) {
        state->command[state->command_length++] = character;
        state->command[state->command_length] = '\0';
        return true;
    }
    return true;
}

static bool handle_visual_key(vi_state *state, vi_buffer *buffer, const ude_event *event)
{
    int key = event->data.key.keycode;
    char character = event->data.key.character;
    size_t cursor = doc_cursor(buffer);
    size_t start = state->visual_anchor < cursor ? state->visual_anchor : cursor;
    size_t end = state->visual_anchor < cursor ? cursor : state->visual_anchor;

    if (key == UDE_KEY_ESCAPE) {
        state->mode = VI_MODE_NORMAL;
        set_message(state, "");
        return true;
    }
    if (character == 'h' || key == UDE_KEY_LEFT) {
        if (cursor > 0)
            doc_set_cursor(buffer, cursor - 1);
        return true;
    }
    if (character == 'l' || key == UDE_KEY_RIGHT) {
        if (cursor < doc_length(buffer))
            doc_set_cursor(buffer, cursor + 1);
        return true;
    }
    if (character == 'j' || key == UDE_KEY_DOWN) {
        move_vertical(buffer, 1);
        return true;
    }
    if (character == 'k' || key == UDE_KEY_UP) {
        move_vertical(buffer, -1);
        return true;
    }
    if (character == 'y') {
        size_t selection_end = end < doc_length(buffer) ? end + 1 : end;
        state->yank_length = selection_end - start < VI_REGISTER_CAPACITY
                                 ? selection_end - start
                                 : VI_REGISTER_CAPACITY;
        memcpy(state->yank, buffer->data + start, state->yank_length);
        state->yank_linewise = false;
        state->mode = VI_MODE_NORMAL;
        set_message(state, "Yanked selection");
        return true;
    }
    if (character == 'd' || character == 'x') {
        size_t selection_end = end < doc_length(buffer) ? end + 1 : end;
        state->yank_length = selection_end - start < VI_REGISTER_CAPACITY
                                 ? selection_end - start
                                 : VI_REGISTER_CAPACITY;
        memcpy(state->yank, buffer->data + start, state->yank_length);
        state->yank_linewise = false;
        ensure_initial_snapshot(state, buffer);
        doc_delete(buffer, start, selection_end);
        doc_set_cursor(buffer, start);
        clamp_cursor(buffer);
        snapshot_save(state, buffer);
        state->mode = VI_MODE_NORMAL;
        set_message(state, "Deleted selection");
        return true;
    }
    return true;
}

static bool handle_normal_key(vi_state *state, vi_buffer *buffer, const ude_event *event,
                              void *context, vi_command_callback callback)
{
    (void)context;
    (void)callback;
    int key = event->data.key.keycode;
    char character = event->data.key.character;
    size_t cursor = doc_cursor(buffer);
    int count = effective_count(state);

    if (character >= '1' && character <= '9' && state->pending_length == 0) {
        state->count = state->count * 10 + (character - '0');
        return true;
    }
    if (character == '0' && state->count == 0) {
        doc_set_cursor(buffer, line_start(buffer, cursor));
        return true;
    }
    if (state->pending_length > 0) {
        char op = state->pending[0];
        state->pending_length = 0;
        if (op == 'r' && character >= 32 && character < 127) {
            ensure_initial_snapshot(state, buffer);
            if (cursor < doc_length(buffer) && buffer->data[cursor] != '\n') {
                buffer->data[cursor] = character;
                if (buffer->modified != NULL)
                    *buffer->modified = true;
                snapshot_save(state, buffer);
                set_message(state, "Replaced");
            }
            state->count = 0;
            return true;
        }
        if (op == 'g' && character == 'g') {
            jump_to_line(buffer, state->count > 0 ? state->count : 1);
            set_message(state, "Top");
            state->count = 0;
            return true;
        }
        if (op == '>' && character == '>') {
            ensure_initial_snapshot(state, buffer);
            indent_lines(buffer, count, true);
            snapshot_save(state, buffer);
            set_message(state, "Indented");
            state->count = 0;
            return true;
        }
        if (op == '<' && character == '<') {
            ensure_initial_snapshot(state, buffer);
            indent_lines(buffer, count, false);
            snapshot_save(state, buffer);
            set_message(state, "Dedented");
            state->count = 0;
            return true;
        }
        if ((op == 'd' || op == 'y' || op == 'c') &&
            (character == op || character == 'w' || character == '$' || character == '0')) {
            size_t end_pos = cursor;
            ensure_initial_snapshot(state, buffer);
            if (character == op) {
                if (op == 'd') {
                    delete_lines(state, buffer, count);
                    snapshot_save(state, buffer);
                    set_message(state, "Deleted line(s)");
                } else if (op == 'y') {
                    yank_lines(state, buffer, count);
                } else {
                    size_t ls = line_start(buffer, cursor);
                    size_t le = line_end(buffer, cursor);
                    if (le > ls)
                        doc_delete(buffer, ls, le);
                    begin_insert(state, buffer, ls);
                    set_message(state, "-- INSERT --");
                }
            } else {
                if (character == 'w') {
                    doc_set_cursor(buffer, cursor);
                    move_word(buffer, 1);
                    end_pos = doc_cursor(buffer);
                    doc_set_cursor(buffer, cursor);
                } else if (character == '$') {
                    end_pos = line_end(buffer, cursor);
                } else {
                    size_t ls = line_start(buffer, cursor);
                    end_pos = cursor;
                    cursor = ls;
                }
                if (end_pos > cursor) {
                    size_t span = end_pos - cursor;
                    state->yank_length = span < VI_REGISTER_CAPACITY ? span : VI_REGISTER_CAPACITY;
                    memcpy(state->yank, buffer->data + cursor, state->yank_length);
                    state->yank_linewise = false;
                    if (op == 'd' || op == 'c') {
                        doc_delete(buffer, cursor, end_pos);
                        clamp_cursor(buffer);
                    }
                    if (op == 'c') {
                        begin_insert(state, buffer, doc_cursor(buffer));
                        set_message(state, "-- INSERT --");
                    } else if (op == 'd') {
                        snapshot_save(state, buffer);
                        set_message(state, "Deleted");
                    } else {
                        set_message(state, "Yanked");
                    }
                }
            }
            state->count = 0;
            return true;
        }
        state->count = 0;
        set_message(state, "Operator cancelled");
        return true;
    }

    switch (key) {
    case UDE_KEY_ESCAPE:
        state->count = 0;
        set_message(state, "");
        return true;
    case UDE_KEY_LEFT:
        character = 'h';
        break;
    case UDE_KEY_RIGHT:
        character = 'l';
        break;
    case UDE_KEY_UP:
        character = 'k';
        break;
    case UDE_KEY_DOWN:
        character = 'j';
        break;
    default:
        break;
    }

    if (key == 18 || character == 0x12 ||
        ((event->data.key.modifiers & UDE_MODIFIER_CONTROL) != 0U &&
         (character == 'r' || character == 'R' || key == 'r' || key == 'R'))) {
        if (state->undo_index + 1 < state->undo_count) {
            state->undo_index++;
            snapshot_restore(state, buffer, state->undo_index);
            set_message(state, "Redo");
        } else {
            set_message(state, "Already at newest change");
        }
        state->count = 0;
        return true;
    }

    if (character == 'h') {
        doc_set_cursor(buffer, cursor > (size_t)count ? cursor - (size_t)count : 0);
    } else if (character == 'l') {
        size_t target = cursor + (size_t)count;
        size_t end = doc_length(buffer);
        if (target > end)
            target = end;
        doc_set_cursor(buffer, target);
        clamp_cursor(buffer);
    } else if (character == 'j') {
        move_vertical(buffer, count);
    } else if (character == 'k') {
        move_vertical(buffer, -count);
    } else if (character == 'w') {
        for (int step = 0; step < count; step++)
            move_word(buffer, 1);
    } else if (character == 'b') {
        for (int step = 0; step < count; step++)
            move_word(buffer, -1);
    } else if (character == 'e') {
        for (int step = 0; step < count; step++)
            doc_set_cursor(buffer, word_end_forward(buffer, doc_cursor(buffer)));
        clamp_cursor(buffer);
    } else if (character == '^') {
        doc_set_cursor(buffer, first_non_blank(buffer, cursor));
    } else if (character == 'G') {
        jump_to_line(buffer, state->count > 0 ? state->count : 0);
        set_message(state, "Moved to line");
    } else if (character == '%') {
        jump_matching_bracket(buffer);
    } else if (character == '$') {
        doc_set_cursor(buffer, line_end(buffer, cursor));
        clamp_cursor(buffer);
    } else if (character == 'i') {
        begin_insert(state, buffer, cursor);
        set_message(state, "-- INSERT --");
        return true;
    } else if (character == 'I') {
        begin_insert(state, buffer, first_non_blank(buffer, cursor));
        set_message(state, "-- INSERT --");
        return true;
    } else if (character == 'a') {
        size_t position = cursor;
        if (position < doc_length(buffer) && buffer->data[position] != '\n')
            position++;
        begin_insert(state, buffer, position);
        set_message(state, "-- INSERT --");
        return true;
    } else if (character == 'A') {
        begin_insert(state, buffer, line_end(buffer, cursor));
        set_message(state, "-- INSERT --");
        return true;
    } else if (character == 'o') {
        size_t end = line_end(buffer, cursor);
        ensure_initial_snapshot(state, buffer);
        doc_insert(buffer, end, "\n", 1);
        begin_insert(state, buffer, end + 1);
        state->insert_changed = false;
        set_message(state, "-- INSERT --");
        return true;
    } else if (character == 'O') {
        size_t ls = line_start(buffer, cursor);
        ensure_initial_snapshot(state, buffer);
        doc_insert(buffer, ls, "\n", 1);
        begin_insert(state, buffer, ls);
        state->insert_changed = false;
        set_message(state, "-- INSERT --");
        return true;
    } else if (character == 'v') {
        state->mode = VI_MODE_VISUAL;
        state->visual_anchor = cursor;
        set_message(state, "-- VISUAL --");
    } else if (character == 'V') {
        state->mode = VI_MODE_VISUAL;
        state->visual_anchor = line_start(buffer, cursor);
        doc_set_cursor(buffer, line_end(buffer, cursor));
        set_message(state, "-- VISUAL LINE --");
    } else if (character == ':') {
        state->mode = VI_MODE_COMMAND;
        state->search_prompt = false;
        state->command_length = 0;
        state->command[0] = '\0';
        set_message(state, ":");
    } else if (character == '/') {
        start_search(state);
    } else if (character == '*') {
        size_t ws = cursor;
        size_t we = cursor;
        size_t len = doc_length(buffer);
        while (ws > 0 && buffer->data[ws - 1] != ' ' && buffer->data[ws - 1] != '\n' &&
               buffer->data[ws - 1] != '\t')
            ws--;
        while (we < len && buffer->data[we] != ' ' && buffer->data[we] != '\n' &&
               buffer->data[we] != '\t')
            we++;
        if (we > ws) {
            size_t qlen = (we - ws < VI_SEARCH_CAPACITY - 1) ? (we - ws) : (VI_SEARCH_CAPACITY - 1);
            memcpy(state->last_search, buffer->data + ws, qlen);
            state->last_search[qlen] = '\0';
            if (!search_from(state, buffer, state->last_search, true))
                set_message(state, "Pattern not found");
            else
                set_message(state, "Next match");
        }
    } else if (character == 'x') {
        ensure_initial_snapshot(state, buffer);
        delete_characters(state, buffer, count);
        snapshot_save(state, buffer);
        set_message(state, "Deleted character(s)");
    } else if (character == 'X') {
        ensure_initial_snapshot(state, buffer);
        if (cursor > line_start(buffer, cursor)) {
            doc_delete(buffer, cursor - 1, cursor);
            doc_set_cursor(buffer, cursor - 1);
            snapshot_save(state, buffer);
            set_message(state, "Deleted char before");
        }
    } else if (character == 'D' || character == 'C') {
        size_t le = line_end(buffer, cursor);
        ensure_initial_snapshot(state, buffer);
        if (le > cursor) {
            size_t span = le - cursor;
            state->yank_length = span < VI_REGISTER_CAPACITY ? span : VI_REGISTER_CAPACITY;
            memcpy(state->yank, buffer->data + cursor, state->yank_length);
            state->yank_linewise = false;
            doc_delete(buffer, cursor, le);
            clamp_cursor(buffer);
        }
        if (character == 'C') {
            begin_insert(state, buffer, doc_cursor(buffer));
            set_message(state, "-- INSERT --");
            state->count = 0;
            return true;
        }
        snapshot_save(state, buffer);
        set_message(state, "Deleted to EOL");
    } else if (character == 's') {
        ensure_initial_snapshot(state, buffer);
        delete_characters(state, buffer, 1);
        begin_insert(state, buffer, doc_cursor(buffer));
        set_message(state, "-- INSERT --");
        state->count = 0;
        return true;
    } else if (character == 'S') {
        size_t ls = line_start(buffer, cursor);
        size_t le = line_end(buffer, cursor);
        ensure_initial_snapshot(state, buffer);
        if (le > ls)
            doc_delete(buffer, ls, le);
        begin_insert(state, buffer, ls);
        set_message(state, "-- INSERT --");
        state->count = 0;
        return true;
    } else if (character == '~') {
        ensure_initial_snapshot(state, buffer);
        for (int step = 0; step < count && doc_cursor(buffer) < doc_length(buffer); step++) {
            size_t c = doc_cursor(buffer);
            char ch = buffer->data[c];
            if (ch == '\n')
                break;
            if (ch >= 'a' && ch <= 'z')
                buffer->data[c] = (char)(ch - ('a' - 'A'));
            else if (ch >= 'A' && ch <= 'Z')
                buffer->data[c] = (char)(ch + ('a' - 'A'));
            doc_set_cursor(buffer, c + 1);
        }
        clamp_cursor(buffer);
        if (buffer->modified != NULL)
            *buffer->modified = true;
        snapshot_save(state, buffer);
    } else if (character == 'J') {
        size_t le = line_end(buffer, cursor);
        if (le < doc_length(buffer)) {
            size_t next_start = le + 1;
            size_t ws_end = next_start;
            ensure_initial_snapshot(state, buffer);
            while (ws_end < doc_length(buffer) &&
                   (buffer->data[ws_end] == ' ' || buffer->data[ws_end] == '\t'))
                ws_end++;
            doc_delete(buffer, le, ws_end);
            doc_insert(buffer, le, " ", 1);
            doc_set_cursor(buffer, le);
            snapshot_save(state, buffer);
            set_message(state, "Joined lines");
        }
    } else if (character == 'd' || character == 'y' || character == 'c' ||
               character == 'g' || character == 'r' || character == '>' || character == '<') {
        state->pending[0] = character;
        state->pending_length = 1;
    } else if (character == 'p' || character == 'P') {
        ensure_initial_snapshot(state, buffer);
        paste_register(state, buffer, count, character == 'P');
        snapshot_save(state, buffer);
        set_message(state, "Pasted");
    } else if (character == 'u') {
        if (state->undo_index > 0) {
            state->undo_index--;
            snapshot_restore(state, buffer, state->undo_index);
            set_message(state, "Undo");
        } else {
            set_message(state, "Already at oldest change");
        }
    } else if (character == 'n') {
        if (state->last_search[0] == '\0' || !search_from(state, buffer, state->last_search, true))
            set_message(state, "No previous search");
        else
            set_message(state, "Next match");
    } else if (character == 'N') {
        if (state->last_search[0] == '\0' ||
            !search_from(state, buffer, state->last_search, false))
            set_message(state, "No previous search");
        else
            set_message(state, "Previous match");
    } else if (key == UDE_KEY_HOME) {
        doc_set_cursor(buffer, line_start(buffer, cursor));
    } else if (key == UDE_KEY_END) {
        doc_set_cursor(buffer, line_end(buffer, cursor));
        clamp_cursor(buffer);
    } else {
        state->count = 0;
        return true;
    }
    state->count = 0;
    return true;
}

void vi_init(vi_state *state, bool enabled)
{
    if (state == NULL)
        return;
    memset(state, 0, sizeof(*state));
    state->enabled = enabled;
    state->mode = enabled ? VI_MODE_NORMAL : VI_MODE_NORMAL;
    state->undo_count = 0;
    state->undo_index = -1;
    snprintf(state->message, sizeof(state->message), "%s",
             enabled ? "-- NORMAL --" : "Conventional editing");
}

void vi_set_enabled(vi_state *state, bool enabled)
{
    if (state == NULL)
        return;
    state->enabled = enabled;
    state->mode = VI_MODE_NORMAL;
    state->search_prompt = false;
    state->pending_length = 0;
    state->count = 0;
    state->command_length = 0;
    state->command[0] = '\0';
    set_message(state, enabled ? "-- NORMAL --" : "Conventional editing");
}

void vi_reset(vi_state *state)
{
    if (state == NULL)
        return;
    memset(state, 0, sizeof(*state));
    state->undo_index = -1;
}

const char *vi_mode_name(vi_mode mode)
{
    switch (mode) {
    case VI_MODE_INSERT:
        return "INSERT";
    case VI_MODE_VISUAL:
        return "VISUAL";
    case VI_MODE_COMMAND:
        return "COMMAND";
    case VI_MODE_NORMAL:
    default:
        return "NORMAL";
    }
}

void vi_render_status(const vi_state *state, char *buffer, size_t capacity)
{
    if (state == NULL || buffer == NULL || capacity == 0)
        return;

    if (!state->enabled) {
        snprintf(buffer, capacity, "Conventional");
        return;
    }

    if (state->mode == VI_MODE_COMMAND && state->search_prompt)
        snprintf(buffer, capacity, "/%s", state->search);
    else if (state->mode == VI_MODE_COMMAND)
        snprintf(buffer, capacity, ":%s", state->command);
    else
        snprintf(buffer, capacity, "-- VIM %s --%s%s", vi_mode_name(state->mode),
                 state->message[0] != '\0' ? "  " : "", state->message);
}

static bool handle_key_internal(vi_state *state, vi_buffer *buffer, const ude_event *event,
                                void *context, vi_command_callback callback)
{
    if (state == NULL || buffer == NULL || event == NULL || buffer->data == NULL ||
        buffer->length == NULL || buffer->cursor == NULL)
        return false;

    if (!state->enabled)
        return false;

    if (event->type == UDE_EVENT_KEY_UP)
        return true;
    if (event->type != UDE_EVENT_KEY_DOWN)
        return false;

    ensure_initial_snapshot(state, buffer);

    if (state->mode == VI_MODE_INSERT)
        return handle_insert(state, buffer, event);
    if (state->mode == VI_MODE_VISUAL)
        return handle_visual_key(state, buffer, event);
    if (state->mode == VI_MODE_COMMAND) {
        if (state->search_prompt)
            return handle_search_key(state, buffer, event);
        return handle_command_key(state, buffer, event, context, callback);
    }

    return handle_normal_key(state, buffer, event, context, callback);
}

bool vi_handle_key(vi_state *state, vi_buffer *buffer, const ude_event *event,
                   void *command_context, vi_command_callback command_callback)
{
    bool changed_before = buffer != NULL && buffer->length != NULL ? *buffer->length : 0;

    if (!handle_key_internal(state, buffer, event, command_context, command_callback))
        return false;

    if (state != NULL && state->enabled && state->mode == VI_MODE_INSERT &&
        buffer != NULL && buffer->length != NULL && *buffer->length != changed_before)
        state->insert_changed = true;
    return true;
}

bool vi_test_handle_text(vi_state *state, vi_buffer *buffer, const char *keys, void *context,
                         vi_command_callback callback)
{
    if (state == NULL || buffer == NULL || keys == NULL)
        return false;

    for (const char *cursor = keys; *cursor != '\0'; cursor++) {
        ude_event event;
        if (*cursor == '\n')
            event = ude_event_make_key(UDE_EVENT_KEY_DOWN, UDE_KEY_ENTER, '\r', 0);
        else if (*cursor == 27)
            event = ude_event_make_key(UDE_EVENT_KEY_DOWN, UDE_KEY_ESCAPE, '\0', 0);
        else if (*cursor == 8)
            event = ude_event_make_key(UDE_EVENT_KEY_DOWN, UDE_KEY_BACKSPACE, '\b', 0);
        else
            event = ude_event_make_key(UDE_EVENT_KEY_DOWN, (int)(unsigned char)*cursor, *cursor,
                                       0);
        (void)vi_handle_key(state, buffer, &event, context, callback);
    }
    return true;
}
