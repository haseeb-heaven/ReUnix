/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_menu.h"

#include <stdio.h>
#include <string.h>

#include "ude/ude_platform.h"

#define UDE_MENU_DEFAULT_PATH "/etc/ude-menu.conf"

static char menu_file_path[UDE_PATH_CAPACITY] = UDE_MENU_DEFAULT_PATH;
static bool menu_enabled[UDE_MENU_MAX_ENTRIES];
static bool menu_loaded = false;

void ude_menu_set_file_path(const char *path)
{
    if (path == NULL || path[0] == '\0') {
        snprintf(menu_file_path, sizeof(menu_file_path), "%s", UDE_MENU_DEFAULT_PATH);
    } else {
        snprintf(menu_file_path, sizeof(menu_file_path), "%s", path);
    }
    menu_loaded = false;
}

const char *ude_menu_file_path(void)
{
    return menu_file_path;
}

void ude_menu_reset(void)
{
    for (int index = 0; index < UDE_MENU_MAX_ENTRIES; index++) {
        menu_enabled[index] = true;
    }
    menu_loaded = true;
}

bool ude_menu_load(void)
{
    char data[512];
    size_t length = 0;
    char error[UDE_ERROR_CAPACITY];

    ude_menu_reset();
    if (!ude_platform_read_file(menu_file_path, data, sizeof(data) - 1U, &length,
                                error, sizeof(error))) {
        return false;
    }
    data[length] = '\0';
    {
        const char *cursor = data;
        while (*cursor != '\0') {
            int identifier = 0;
            int enabled = 1;
            const char *scan = cursor;

            while (*scan >= '0' && *scan <= '9') {
                identifier = identifier * 10 + (*scan - '0');
                scan++;
            }
            if (*scan == '=') {
                scan++;
                enabled = (*scan != '0');
            }
            if (identifier > 0 && identifier < UDE_MENU_MAX_ENTRIES) {
                menu_enabled[identifier] = enabled != 0;
            }
            const char *line_end = strchr(cursor, '\n');
            if (line_end == NULL) {
                break;
            }
            cursor = line_end + 1;
        }
    }
    return true;
}

bool ude_menu_is_enabled(int identifier)
{
    if (!menu_loaded) {
        (void)ude_menu_load();
    }
    if (identifier <= 0 || identifier >= UDE_MENU_MAX_ENTRIES) {
        return true;
    }
    return menu_enabled[identifier];
}

void ude_menu_set_enabled(int identifier, bool enabled)
{
    if (!menu_loaded) {
        (void)ude_menu_load();
    }
    if (identifier > 0 && identifier < UDE_MENU_MAX_ENTRIES) {
        menu_enabled[identifier] = enabled;
    }
}

bool ude_menu_save(void)
{
    char data[512];
    size_t offset = 0;
    char error[UDE_ERROR_CAPACITY];
    bool ok;

    if (!menu_loaded) {
        (void)ude_menu_load();
    }
    for (int identifier = 1; identifier < UDE_MENU_MAX_ENTRIES; identifier++) {
        if (!menu_enabled[identifier]) {
            int written = snprintf(data + offset, sizeof(data) - offset, "%d=0\n", identifier);
            if (written > 0) {
                offset += (size_t)written;
            }
        }
    }
    if (offset == 0U) {
        snprintf(data, sizeof(data), "# all launcher entries visible\n");
        offset = strlen(data);
    }
    ok = ude_platform_write_file(menu_file_path, data, offset, error, sizeof(error));
    return ok;
}

bool ude_menu_any_hidden(void)
{
    if (!menu_loaded) {
        (void)ude_menu_load();
    }
    for (int identifier = 1; identifier < UDE_MENU_MAX_ENTRIES; identifier++) {
        if (!menu_enabled[identifier]) {
            return true;
        }
    }
    return false;
}
