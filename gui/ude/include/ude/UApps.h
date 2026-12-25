/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_APPS_H
#define UDE_APPS_H

#include <stdbool.h>

#include "ude/ude_wm.h"

typedef bool (*ude_app_launch_callback)(void *context, int action_id, const char *argument);

bool ude_app_open_manager(ude_window_manager *manager, ude_app_launch_callback callback,
                          void *context);
bool ude_app_open_calculator(ude_window_manager *manager);
bool ude_app_open_sysmon(ude_window_manager *manager, const char *active_user,
                         int display_width, int display_height);
bool ude_app_open_calendar(ude_window_manager *manager, bool *clock_24h_flag);
bool ude_app_open_cmd_browser(ude_window_manager *manager, ude_app_launch_callback callback,
                              void *context);
bool ude_app_open_image_viewer(ude_window_manager *manager, const char *image_path);
bool ude_app_open_trash(ude_window_manager *manager, const char *trash_dir,
                        const char *restore_dir);
bool ude_app_open_paint(ude_window_manager *manager, const char *save_dir);
void ude_apps_reset(void);

#endif
