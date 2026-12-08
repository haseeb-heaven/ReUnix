/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_SESSION_H
#define UDE_SESSION_H

#include <stdbool.h>

#include "ude/ude_platform.h"
#include "ude/ude_wm.h"

#define UDE_SESSION_MAX_WINDOWS 16

typedef struct ude_session_window {
    int kind;
    ude_rect frame;
    ude_rect restore_frame;
    int workspace;
    int state;
} ude_session_window;

typedef struct ude_session {
    char path[UDE_PATH_CAPACITY];
    ude_session_window windows[UDE_SESSION_MAX_WINDOWS];
    int count;
    int active_workspace;
    bool locked;
    char locked_user[32];
    bool dirty;
} ude_session;

void ude_session_init(ude_session *session, const char *path);
void ude_session_capture(ude_session *session, ude_window_manager *manager);
bool ude_session_save(ude_session *session);
bool ude_session_load(ude_session *session);
void ude_session_lock(ude_session *session, const char *user);
bool ude_session_unlock(ude_session *session, const char *password, const char *expected);
bool ude_session_is_locked(const ude_session *session);

#endif
