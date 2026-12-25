/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_VI_MODE_H
#define UDE_VI_MODE_H

#include <stdbool.h>
#include <stddef.h>

#include "ude/ude_event.h"
#include "ude/ude_platform.h"

#define VI_UNDO_DEPTH 4
#define VI_UNDO_CAPACITY 16384
#define VI_REGISTER_CAPACITY 1024
#define VI_COMMAND_CAPACITY 96
#define VI_SEARCH_CAPACITY 64
#define VI_MESSAGE_CAPACITY 96

typedef enum vi_mode {
    VI_MODE_NORMAL = 0,
    VI_MODE_INSERT,
    VI_MODE_VISUAL,
    VI_MODE_COMMAND
} vi_mode;

typedef struct vi_buffer {
    char *data;
    size_t capacity;
    size_t *length;
    size_t *cursor;
    bool *modified;
} vi_buffer;

typedef bool (*vi_command_callback)(void *context, const char *command, char *message,
                                    size_t capacity);

typedef struct vi_state {
    bool enabled;
    vi_mode mode;
    bool search_prompt;
    char pending[8];
    int pending_length;
    int count;
    char command[VI_COMMAND_CAPACITY];
    size_t command_length;
    char search[VI_SEARCH_CAPACITY];
    size_t search_length;
    char last_search[VI_SEARCH_CAPACITY];
    char message[VI_MESSAGE_CAPACITY];
    char yank[VI_REGISTER_CAPACITY];
    size_t yank_length;
    bool yank_linewise;
    size_t visual_anchor;
    bool insert_changed;
    char undo_data[VI_UNDO_DEPTH][VI_UNDO_CAPACITY];
    size_t undo_length[VI_UNDO_DEPTH];
    size_t undo_cursor[VI_UNDO_DEPTH];
    int undo_count;
    int undo_index;
} vi_state;

void vi_init(vi_state *state, bool enabled);
void vi_set_enabled(vi_state *state, bool enabled);
void vi_reset(vi_state *state);
const char *vi_mode_name(vi_mode mode);
void vi_render_status(const vi_state *state, char *buffer, size_t capacity);
bool vi_handle_key(vi_state *state, vi_buffer *buffer, const ude_event *event,
                   void *command_context, vi_command_callback command_callback);
bool vi_test_handle_text(vi_state *state, vi_buffer *buffer, const char *keys, void *context,
                         vi_command_callback callback);

#endif
