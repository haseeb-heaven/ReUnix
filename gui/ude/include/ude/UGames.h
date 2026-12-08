/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_GAMES_H
#define UDE_GAMES_H

#include <stdbool.h>

#include "ude/UApps.h"
#include "ude/ude_wm.h"

bool ude_game_is_supported(const char *path_or_name);
bool ude_game_open_gui(ude_window_manager *manager, const char *path_or_name);
bool ude_app_open_games(ude_window_manager *manager, ude_app_launch_callback cli_callback,
                        void *cli_context);

#endif
