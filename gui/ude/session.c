/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_session.h"

#include <stdio.h>
#include <string.h>

void ude_session_init(ude_session *session, const char *path)
{
    if (session == NULL)
        return;
    memset(session, 0, sizeof(*session));
    if (path != NULL)
        snprintf(session->path, sizeof(session->path), "%s", path);
}

void ude_session_capture(ude_session *session, ude_window_manager *manager)
{
    int captured = 0;

    if (session == NULL || manager == NULL)
        return;

    memset(session->windows, 0, sizeof(session->windows));
    session->count = 0;
    session->active_workspace = manager->current_workspace;

    for (int slot = 0; slot < UDE_MAX_WINDOWS && captured < UDE_SESSION_MAX_WINDOWS; slot++) {
        ude_window *window = &manager->windows[slot];
        ude_session_window *snapshot;

        if (!window->in_use)
            continue;
        snapshot = &session->windows[captured++];
        snapshot->kind = (int)window->kind;
        snapshot->frame = window->frame;
        snapshot->restore_frame = window->restore_frame;
        snapshot->workspace = window->workspace;
        snapshot->state = (int)window->state;
    }
    session->count = captured;
    session->dirty = true;
}

bool ude_session_save(ude_session *session)
{
    char buffer[4096];
    char error[UDE_ERROR_CAPACITY] = {0};
    size_t used = 0;
    int written;

    if (session == NULL || session->path[0] == '\0')
        return false;

    written = snprintf(buffer, sizeof(buffer), "workspace=%d\ncount=%d\n",
                       session->active_workspace, session->count);
    if (written < 0)
        return false;
    used = (size_t)written;

    for (int index = 0; index < session->count; index++) {
        const ude_session_window *window = &session->windows[index];
        written = snprintf(buffer + used, sizeof(buffer) - used,
                           "window=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", window->kind,
                           window->frame.x, window->frame.y, window->frame.width,
                           window->frame.height, window->restore_frame.x,
                           window->restore_frame.y, window->restore_frame.width,
                           window->restore_frame.height, window->workspace, window->state);
        if (written < 0 || (size_t)written >= sizeof(buffer) - used)
            return false;
        used += (size_t)written;
    }

    if (!ude_platform_write_file(session->path, buffer, used, error, sizeof(error)))
        return false;
    session->dirty = false;
    return true;
}

static bool parse_int(const char **cursor, int *value)
{
    int result = 0;
    int sign = 1;
    const char *text = *cursor;

    if (*text == '-') {
        sign = -1;
        text++;
    }
    if (*text < '0' || *text > '9')
        return false;
    while (*text >= '0' && *text <= '9') {
        result = result * 10 + (*text - '0');
        text++;
    }
    *value = result * sign;
    *cursor = text;
    return true;
}

bool ude_session_load(ude_session *session)
{
    char buffer[4096];
    char error[UDE_ERROR_CAPACITY] = {0};
    size_t length = 0;
    const char *cursor;

    if (session == NULL || session->path[0] == '\0')
        return false;
    if (!ude_platform_read_file(session->path, buffer, sizeof(buffer), &length, error,
                                sizeof(error)))
        return false;
    buffer[length] = '\0';
    session->count = 0;
    session->active_workspace = 0;
    session->locked = false;
    session->locked_user[0] = '\0';

    cursor = buffer;
    while (*cursor != '\0') {
        const char *line_end = strchr(cursor, '\n');
        size_t line_length = line_end != NULL ? (size_t)(line_end - cursor) : strlen(cursor);

        if (line_length > 7 && strncmp(cursor, "workspace=", 10) == 0) {
            const char *value_cursor = cursor + 10;
            (void)parse_int(&value_cursor, &session->active_workspace);
        } else if (line_length > 6 && strncmp(cursor, "count=", 6) == 0) {
            const char *value_cursor = cursor + 6;
            (void)parse_int(&value_cursor, &session->count);
        } else if (line_length > 7 && strncmp(cursor, "window=", 7) == 0) {
            int values[11];
            const char *value_cursor = cursor + 7;
            bool valid = true;

            for (int index = 0; index < 11 && valid; index++) {
                valid = parse_int(&value_cursor, &values[index]);
                if (valid && index < 10 && *value_cursor == ',')
                    value_cursor++;
                else if (valid && index < 10)
                    valid = false;
            }
            if (valid && session->count < UDE_SESSION_MAX_WINDOWS) {
                ude_session_window *window = &session->windows[session->count++];
                window->kind = values[0];
                window->frame = ude_rect_make(values[1], values[2], values[3], values[4]);
                window->restore_frame =
                    ude_rect_make(values[5], values[6], values[7], values[8]);
                window->workspace = values[9] >= 0 && values[9] < UDE_MAX_WORKSPACES
                                        ? values[9]
                                        : 0;
                window->state = values[10];
                (void)value_cursor;
            }
        }

        if (line_end == NULL)
            break;
        cursor = line_end + 1;
    }

    if (session->count < 0 || session->count > UDE_SESSION_MAX_WINDOWS)
        session->count = 0;
    if (session->active_workspace < 0 || session->active_workspace >= UDE_MAX_WORKSPACES)
        session->active_workspace = 0;
    return true;
}

void ude_session_lock(ude_session *session, const char *user)
{
    if (session == NULL)
        return;
    session->locked = true;
    snprintf(session->locked_user, sizeof(session->locked_user), "%s",
             user != NULL ? user : "root");
}

bool ude_session_unlock(ude_session *session, const char *password, const char *expected)
{
    if (session == NULL || !session->locked)
        return false;
    if (password == NULL || expected == NULL || strcmp(password, expected) != 0)
        return false;
    session->locked = false;
    session->locked_user[0] = '\0';
    return true;
}

bool ude_session_is_locked(const ude_session *session)
{
    return session != NULL && session->locked;
}
