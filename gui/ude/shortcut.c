/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_shortcut.h"

#include <string.h>

void ude_shortcuts_init(ude_shortcut_table *table)
{
    if (table == NULL)
        return;

    memset(table, 0, sizeof(*table));
    ude_shortcuts_bind(table, 't', 't', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_LAUNCH_TERMINAL);
    ude_shortcuts_bind(table, 'f', 'f', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_LAUNCH_FILE_MANAGER);
    ude_shortcuts_bind(table, 'e', 'e', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_LAUNCH_TEXT_EDITOR);
    ude_shortcuts_bind(table, 's', 's', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_OPEN_SETTINGS);
    ude_shortcuts_bind(table, UDE_KEY_LEFT, '\0', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_WORKSPACE_PREVIOUS);
    ude_shortcuts_bind(table, UDE_KEY_RIGHT, '\0', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_WORKSPACE_NEXT);
    ude_shortcuts_bind(table, 'd', 'd', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_SHOW_DESKTOP);
    ude_shortcuts_bind(table, 'l', 'l', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_LOCK_SESSION);
    ude_shortcuts_bind(table, 'o', 'o', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_OPEN_OVERVIEW);
    ude_shortcuts_bind(table, ' ', ' ', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_OPEN_SEARCH);
    /* KDE KRunner-style global search on Alt+Space. */
    ude_shortcuts_bind(table, ' ', ' ', UDE_MODIFIER_ALT, UDE_DESKTOP_ACTION_OPEN_SEARCH);
    ude_shortcuts_bind(table, 'n', 'n', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_OPEN_NOTIFICATIONS);
    ude_shortcuts_bind(table, 'g', 'g', UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_OPEN_SNAKE);
    ude_shortcuts_bind(table, 'v', 'v', UDE_MODIFIER_CONTROL | UDE_MODIFIER_SHIFT,
                       UDE_DESKTOP_ACTION_OPEN_CLIPBOARD);
    ude_shortcuts_bind(table, UDE_KEY_TAB, '\0', UDE_MODIFIER_ALT | UDE_MODIFIER_SHIFT,
                       UDE_DESKTOP_ACTION_SWITCHER_PREVIOUS);
    ude_shortcuts_bind(table, UDE_KEY_TAB, '\0', UDE_MODIFIER_ALT,
                       UDE_DESKTOP_ACTION_SWITCHER_NEXT);
}

bool ude_shortcuts_bind(ude_shortcut_table *table, int keycode, char character,
                        uint32_t modifiers, ude_desktop_action action)
{
    if (table == NULL || table->count >= UDE_SHORTCUT_MAX ||
        action == UDE_DESKTOP_ACTION_NONE)
        return false;

    table->bindings[table->count].keycode = keycode;
    table->bindings[table->count].character = character;
    table->bindings[table->count].modifiers = modifiers;
    table->bindings[table->count].action = action;
    table->bindings[table->count].enabled = true;
    table->count++;
    return true;
}

bool ude_shortcuts_match(const ude_shortcut_table *table, const ude_event *event,
                         ude_desktop_action *out_action)
{
    char character;

    if (table == NULL || event == NULL || event->type != UDE_EVENT_KEY_DOWN)
        return false;

    character = event->data.key.character;
    if (character >= 'A' && character <= 'Z')
        character = (char)(character - 'A' + 'a');

    for (int index = 0; index < table->count; index++) {
        const ude_shortcut *binding = &table->bindings[index];
        char binding_character = binding->character;

        if (!binding->enabled)
            continue;
        if (binding_character >= 'A' && binding_character <= 'Z')
            binding_character = (char)(binding_character - 'A' + 'a');
        if (binding->keycode != event->data.key.keycode)
            continue;
        if (binding_character != '\0' && binding_character != character &&
            (binding->modifiers & (UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT)) == 0)
            continue;
        if ((event->data.key.modifiers & binding->modifiers) != binding->modifiers)
            continue;
        if (out_action != NULL)
            *out_action = binding->action;
        return true;
    }
    return false;
}

const char *ude_shortcuts_action_name(ude_desktop_action action)
{
    switch (action) {
    case UDE_DESKTOP_ACTION_LAUNCH_TERMINAL:
        return "Open Terminal";
    case UDE_DESKTOP_ACTION_LAUNCH_FILE_MANAGER:
        return "Open Files";
    case UDE_DESKTOP_ACTION_LAUNCH_TEXT_EDITOR:
        return "Open Editor";
    case UDE_DESKTOP_ACTION_OPEN_SETTINGS:
        return "Open Settings";
    case UDE_DESKTOP_ACTION_OPEN_SYSMON:
        return "System Monitor";
    case UDE_DESKTOP_ACTION_OPEN_CALCULATOR:
        return "Calculator";
    case UDE_DESKTOP_ACTION_OPEN_SNAKE:
        return "Snake";
    case UDE_DESKTOP_ACTION_WORKSPACE_NEXT:
        return "Next Workspace";
    case UDE_DESKTOP_ACTION_WORKSPACE_PREVIOUS:
        return "Previous Workspace";
    case UDE_DESKTOP_ACTION_SHOW_DESKTOP:
        return "Show Desktop";
    case UDE_DESKTOP_ACTION_LOCK_SESSION:
        return "Lock Session";
    case UDE_DESKTOP_ACTION_OPEN_OVERVIEW:
        return "Overview";
    case UDE_DESKTOP_ACTION_OPEN_SEARCH:
        return "Search";
    case UDE_DESKTOP_ACTION_OPEN_NOTIFICATIONS:
        return "Notifications";
    case UDE_DESKTOP_ACTION_OPEN_CLIPBOARD:
        return "Clipboard History";
    case UDE_DESKTOP_ACTION_SWITCHER_NEXT:
        return "Next Window";
    case UDE_DESKTOP_ACTION_SWITCHER_PREVIOUS:
        return "Previous Window";
    default:
        return "Unbound";
    }
}
