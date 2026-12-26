/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_catalog.h"

#include <string.h>

static const ude_app_catalog_entry catalog_entries[] = {
    {1, "Terminal", "Terminal", "System", ">_", {0x22, 0xc5, 0x5e},
     UDE_DESKTOP_ACTION_LAUNCH_TERMINAL, true, "HYBRID"},
    {2, "Files", "Files", "System", "[]", {0x3d, 0xae, 0xe9},
     UDE_DESKTOP_ACTION_LAUNCH_FILE_MANAGER, true, "MODERN"},
    {3, "Editor", "Editor", "Office", "Ed", {0xf5, 0x9e, 0x0b},
     UDE_DESKTOP_ACTION_LAUNCH_TEXT_EDITOR, true, "MODERN"},
    {4, "Settings", "Settings", "System", "* ", {0xf4, 0x3f, 0x5e},
     UDE_DESKTOP_ACTION_OPEN_SETTINGS, true, "MODERN"},
    {5, "Apps", "Apps", "System", "::", {0x06, 0xb6, 0xd4},
     UDE_DESKTOP_ACTION_OPEN_APP_MANAGER, false, "MODERN"},
    {6, "Paint", "Paint", "Graphics", "Pt", {0xa8, 0x55, 0xf7},
     UDE_DESKTOP_ACTION_OPEN_PAINT, false, "MODERN"},
    {7, "Trash", "Trash", "System", "Tr", {0xef, 0x44, 0x44},
     UDE_DESKTOP_ACTION_OPEN_TRASH, false, "MODERN"},
    {8, "Calculator", "Calculator", "Utilities", "+=", {0x06, 0xb6, 0xd4},
     UDE_DESKTOP_ACTION_OPEN_CALCULATOR, false, "MODERN"},
    {9, "Monitor", "Monitor", "System", "%%", {0x8b, 0x5c, 0xf6},
     UDE_DESKTOP_ACTION_OPEN_SYSMON, false, "HYBRID"},
    {10, "Calendar", "Calendar", "Utilities", "31", {0xec, 0x48, 0x99},
     UDE_DESKTOP_ACTION_OPEN_CLOCK, false, "HYBRID"},
    {11, "Utilities", "Utilities", "AT&T Unix", "$ ", {0x10, 0xb9, 0x81},
     UDE_DESKTOP_ACTION_OPEN_CMD_BROWSER, false, "ORIGINAL"},
    {12, "System Info", "Info", "System", "i ", {0x64, 0x74, 0x8b},
     UDE_DESKTOP_ACTION_OPEN_SYSTEM_INFO, false, "HYBRID"},
    {13, "Search", "Search", "System", "/ ", {0x3d, 0xae, 0xe9},
     UDE_DESKTOP_ACTION_OPEN_SEARCH, false, "MODERN"},
    {14, "Devices", "Devices", "System", "HD", {0x0e, 0x9f, 0x8e},
     UDE_DESKTOP_ACTION_OPEN_DEVICES, false, "HYBRID"},
    {15, "Nuklear Studio", "UNuklear", "Utilities", "Nk", {0x14, 0xb8, 0xa6},
     UDE_DESKTOP_ACTION_OPEN_NUKLEAR, false, "MODERN"},
    {16, "Games", "Games", "Games", "Gm", {0xa8, 0x55, 0xf7},
     UDE_DESKTOP_ACTION_OPEN_GAMES, false, "MODERN"},
    {17, "Snake", "Snake", "Games", "Sn", {0x22, 0xc5, 0x5e},
     UDE_DESKTOP_ACTION_OPEN_SNAKE, false, "MODERN"},
    {18, "Archive", "Archive", "Utilities", "Ar", {0x0e, 0x9f, 0x8e},
     UDE_DESKTOP_ACTION_OPEN_ARCHIVE, false, "HYBRID"},
    {19, "Screenshot", "Screenshot", "Utilities", "Sc", {0xf5, 0x9e, 0x0b},
     UDE_DESKTOP_ACTION_OPEN_SCREENSHOT, false, "MODERN"},
    {20, "Disk Usage", "Disk", "System", "Du", {0x3d, 0xae, 0xe9},
     UDE_DESKTOP_ACTION_OPEN_DISKUSAGE, false, "HYBRID"},
    {21, "Packages", "Packages", "System", "Pk", {0xa8, 0x55, 0xf7},
     UDE_DESKTOP_ACTION_OPEN_PACKAGES, false, "HYBRID"},
    {22, "Menu Editor", "Menu", "System", "Me", {0xf4, 0x3f, 0x5e},
     UDE_DESKTOP_ACTION_OPEN_MENU_EDITOR, false, "MODERN"},
    {23, "Clock", "Clock", "Utilities", "Cl", {0x22, 0xc5, 0x5e},
     UDE_DESKTOP_ACTION_OPEN_CLOCK_APP, false, "HYBRID"},
    {24, "Browser", "Browser", "Internet", "Ww", {0x06, 0xb6, 0xd4},
     UDE_DESKTOP_ACTION_OPEN_BROWSER, false, "MODERN"},
    {25, "Documents", "Docs", "Office", "Dc", {0x64, 0x74, 0x8b},
     UDE_DESKTOP_ACTION_OPEN_DOCUMENTS, false, "MODERN"},
};


const ude_app_catalog_entry *ude_catalog_entries(void)
{
    return catalog_entries;
}

int ude_catalog_count(void)
{
    return (int)(sizeof(catalog_entries) / sizeof(catalog_entries[0]));
}

const ude_app_catalog_entry *ude_catalog_by_identifier(int identifier)
{
    for (int index = 0; index < ude_catalog_count(); index++) {
        if (catalog_entries[index].identifier == identifier)
            return &catalog_entries[index];
    }
    return NULL;
}

const ude_app_catalog_entry *ude_catalog_by_action(ude_desktop_action action)
{
    for (int index = 0; index < ude_catalog_count(); index++) {
        if (catalog_entries[index].action == action)
            return &catalog_entries[index];
    }
    return NULL;
}

const char *ude_catalog_short_name(ude_desktop_action action)
{
    const ude_app_catalog_entry *entry = ude_catalog_by_action(action);
    return entry != NULL ? entry->short_name : "App";
}

const char *ude_catalog_origin(ude_desktop_action action)
{
    const ude_app_catalog_entry *entry = ude_catalog_by_action(action);
    return entry != NULL && entry->origin != NULL ? entry->origin : "MODERN";
}
