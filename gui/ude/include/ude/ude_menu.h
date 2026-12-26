/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_MENU_H
#define UDE_MENU_H

#include <stdbool.h>

#define UDE_MENU_MAX_ENTRIES 32

void ude_menu_set_file_path(const char *path);
const char *ude_menu_file_path(void);
void ude_menu_reset(void);
bool ude_menu_load(void);
bool ude_menu_save(void);
bool ude_menu_is_enabled(int identifier);
void ude_menu_set_enabled(int identifier, bool enabled);
bool ude_menu_any_hidden(void);

#endif
