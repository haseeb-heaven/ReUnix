/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_CLIPBOARD_H
#define UDE_CLIPBOARD_H

#include <stdbool.h>

#define UDE_CLIPBOARD_HISTORY_MAX 8
#define UDE_CLIPBOARD_ENTRY_CAPACITY 1024

int ude_clipboard_history_count(void);
const char *ude_clipboard_history_get(int index);
bool ude_clipboard_history_activate(int index);
void ude_clipboard_history_clear(void);

#endif
