/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UAPPS_EXTRA_H
#define UAPPS_EXTRA_H

#include <stdbool.h>

#include "ude/ude_wm.h"

bool ude_app_open_archive(ude_window_manager *manager, const char *directory);
bool ude_app_open_screenshot(ude_window_manager *manager,
                             bool (*request)(void *), const char *(*status)(const void *),
                             void *context);
bool ude_app_open_diskusage(ude_window_manager *manager, const char *directory);
bool ude_app_open_packages(ude_window_manager *manager);
bool ude_app_open_menueditor(ude_window_manager *manager);
bool ude_app_open_clock(ude_window_manager *manager, bool *clock_24h);
bool ude_app_open_browser(ude_window_manager *manager, const char *initial_url);
bool ude_app_open_document(ude_window_manager *manager, const char *path);
void ude_apps_extra_reset(void);

#endif
