/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_SHORTCUT_H
#define UDE_SHORTCUT_H

#include <stdbool.h>
#include <stdint.h>

#include "ude/ude_actions.h"
#include "ude/ude_event.h"

#define UDE_SHORTCUT_MAX 24

typedef struct ude_shortcut {
    int keycode;
    char character;
    uint32_t modifiers;
    ude_desktop_action action;
    bool enabled;
} ude_shortcut;

typedef struct ude_shortcut_table {
    ude_shortcut bindings[UDE_SHORTCUT_MAX];
    int count;
} ude_shortcut_table;

void ude_shortcuts_init(ude_shortcut_table *table);
bool ude_shortcuts_match(const ude_shortcut_table *table, const ude_event *event,
                         ude_desktop_action *out_action);
bool ude_shortcuts_bind(ude_shortcut_table *table, int keycode, char character,
                        uint32_t modifiers, ude_desktop_action action);
const char *ude_shortcuts_action_name(ude_desktop_action action);

#endif
