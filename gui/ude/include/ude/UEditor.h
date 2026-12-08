/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_EDITOR_WINDOW_H
#define UDE_EDITOR_WINDOW_H

#include <stdbool.h>

#include "ude/ude_wm.h"
#include "ude/ude_settings.h"

#define UDE_EDITOR_BUFFER_CAPACITY 16384

bool ude_editor_window_open(ude_window_manager *manager, const char *file_path);
void ude_editor_window_reset(void);
void ude_editor_set_settings(ude_settings *settings);
void ude_editor_set_vi_mode(bool enabled);
bool ude_editor_vi_mode_enabled(void);

#endif
