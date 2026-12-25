/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_FILEMAN_WINDOW_H
#define UDE_FILEMAN_WINDOW_H

#include <stdbool.h>

#include "ude/ude_fileman.h"
#include "ude/ude_wm.h"

#define UDE_FILE_MANAGER_WINDOW_CAPACITY 4

typedef bool (*ude_fileman_file_open_function)(void *context, const char *path);

void ude_fileman_window_reset(void);
bool ude_fileman_window_open(ude_window_manager *manager, const char *path,
                             ude_fileman_file_open_function open_file, void *context);
void ude_fileman_window_set_gui_callback(ude_fileman_file_open_function open_gui, void *context);
const char *ude_fileman_window_path(int index);
int ude_fileman_window_count(void);

#endif
