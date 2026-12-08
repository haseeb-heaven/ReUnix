/* ReUnix project code; not part of original Research Unix V7. */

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

static void paste_register(vi_state *state, vi_buffer *buffer, int count)
{
    size_t cursor = doc_cursor(buffer);

    if (state->yank_length == 0)
        return;

    for (int repeat = 0; repeat < count; repeat++) {
        if (state->yank_linewise) {
            size_t end = line_end(buffer, cursor);
            if (end < doc_length(buffer))
                end++;
            if (end > 0 && end <= doc_length(buffer) && buffer->data[end - 1] != '\n')
                doc_insert(buffer, end, "\n", 1);
            doc_insert(buffer, end, state->yank, state->yank_length);
            cursor = end;
        } else {
            size_t insert_at = cursor < doc_length(buffer) ? cursor + 1 : cursor;
            doc_insert(buffer, insert_at, state->yank, state->yank_length);
            cursor = insert_at + state->yank_length - 1;
        }
    }
    doc_set_cursor(buffer, cursor);
    clamp_cursor(buffer);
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
    if (state->pending_length > 0 && (character == 'd' || character == 'y')) {
        char operator = state->pending[0];
        state->pending_length = 0;
        ensure_initial_snapshot(state, buffer);
        if (operator == 'd' && character == 'd') {
            delete_lines(state, buffer, count);
            snapshot_save(state, buffer);
            set_message(state, "Deleted line(s)");
        } else if (operator == 'y' && character == 'y') {
            yank_lines(state, buffer, count);
        } else {
            set_message(state, "Operator cancelled");
        }
        state->count = 0;
        return true;
    }
    if (state->pending_length > 0) {
        state->pending_length = 0;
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
    } else if (character == '$') {
        doc_set_cursor(buffer, line_end(buffer, cursor));
        clamp_cursor(buffer);
    } else if (character == 'i') {
        begin_insert(state, buffer, cursor);
        set_message(state, "-- INSERT --");
        return true;
    } else if (character == 'a') {
        size_t position = cursor;
        if (position < doc_length(buffer) && buffer->data[position] != '\n')
            position++;
        begin_insert(state, buffer, position);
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
    } else if (character == 'v') {
        state->mode = VI_MODE_VISUAL;
        state->visual_anchor = cursor;
        set_message(state, "-- VISUAL --");
    } else if (character == ':') {
        state->mode = VI_MODE_COMMAND;
        state->search_prompt = false;
        state->command_length = 0;
        state->command[0] = '\0';
        set_message(state, ":");
    } else if (character == '/') {
        start_search(state);
    } else if (character == 'x') {
        ensure_initial_snapshot(state, buffer);
        delete_characters(state, buffer, count);
        snapshot_save(state, buffer);
        set_message(state, "Deleted character(s)");
    } else if (character == 'd') {
        state->pending[0] = 'd';
        state->pending_length = 1;
    } else if (character == 'y') {
        state->pending[0] = 'y';
        state->pending_length = 1;
    } else if (character == 'p') {
        ensure_initial_snapshot(state, buffer);
        paste_register(state, buffer, count);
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
    } else if (key == 18 || character == 0x12) {
        if (state->undo_index + 1 < state->undo_count) {
            state->undo_index++;
            snapshot_restore(state, buffer, state->undo_index);
            set_message(state, "Redo");
        } else {
            set_message(state, "Already at newest change");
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
        snprintf(buffer, capacity, "-- %s --%s%s", vi_mode_name(state->mode),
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
