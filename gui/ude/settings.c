/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_settings.h"

#include <stdio.h>
#include <string.h>

static ude_settings_entry *find_entry(ude_settings *settings, const char *key)
{
    if (settings == NULL || key == NULL)
        return NULL;

    for (int index = 0; index < settings->count; index++) {
        if (strcmp(settings->entries[index].key, key) == 0)
            return &settings->entries[index];
    }
    return NULL;
}

static const ude_settings_entry *find_entry_const(const ude_settings *settings, const char *key)
{
    if (settings == NULL || key == NULL)
        return NULL;

    for (int index = 0; index < settings->count; index++) {
        if (strcmp(settings->entries[index].key, key) == 0)
            return &settings->entries[index];
    }
    return NULL;
}

void ude_settings_init(ude_settings *settings, const char *path)
{
    if (settings == NULL)
        return;

    memset(settings, 0, sizeof(*settings));
    if (path != NULL && path[0] != '\0')
        snprintf(settings->path, sizeof(settings->path), "%s", path);
}

void ude_settings_reset(ude_settings *settings)
{
    if (settings == NULL)
        return;

    settings->count = 0;
    settings->dirty = true;
}

bool ude_settings_load(ude_settings *settings)
{
    char buffer[UDE_SETTINGS_MAX_ENTRIES * (UDE_SETTINGS_KEY_CAPACITY +
                                            UDE_SETTINGS_VALUE_CAPACITY + 4)];
    char error[UDE_ERROR_CAPACITY] = {0};
    size_t length = 0;
    size_t position = 0;

    if (settings == NULL)
        return false;

    settings->count = 0;
    settings->dirty = false;
    if (settings->path[0] == '\0')
        return false;
    if (!ude_platform_read_file(settings->path, buffer, sizeof(buffer), &length, error,
                                sizeof(error)))
        return false;

    buffer[length] = '\0';
    while (position < length && settings->count < UDE_SETTINGS_MAX_ENTRIES) {
        size_t line_start = position;
        size_t line_end;
        char *separator;

        while (position < length && buffer[position] != '\n')
            position++;
        line_end = position;
        if (position < length)
            position++;

        if (line_end > line_start && buffer[line_start] == '#')
            continue;

        buffer[line_end] = '\0';
        separator = strchr(buffer + line_start, '=');
        if (separator == NULL)
            continue;
        *separator = '\0';

        if (separator - (buffer + line_start) <= 0)
            continue;

        snprintf(settings->entries[settings->count].key,
                 sizeof(settings->entries[settings->count].key), "%s", buffer + line_start);
        snprintf(settings->entries[settings->count].value,
                 sizeof(settings->entries[settings->count].value), "%s", separator + 1);
        settings->count++;
    }

    return true;
}

bool ude_settings_save(ude_settings *settings)
{
    char buffer[UDE_SETTINGS_MAX_ENTRIES * (UDE_SETTINGS_KEY_CAPACITY +
                                            UDE_SETTINGS_VALUE_CAPACITY + 4)];
    char error[UDE_ERROR_CAPACITY] = {0};
    size_t used = 0;

    if (settings == NULL || settings->path[0] == '\0')
        return false;

    buffer[0] = '\0';
    for (int index = 0; index < settings->count; index++) {
        int written = snprintf(buffer + used, sizeof(buffer) - used, "%s=%s\n",
                               settings->entries[index].key, settings->entries[index].value);
        if (written < 0 || (size_t)written >= sizeof(buffer) - used)
            return false;
        used += (size_t)written;
    }

    if (!ude_platform_write_file(settings->path, buffer, used, error, sizeof(error)))
        return false;

    settings->dirty = false;
    return true;
}

const char *ude_settings_get(const ude_settings *settings, const char *key,
                             const char *fallback)
{
    const ude_settings_entry *entry = find_entry_const(settings, key);
    return entry != NULL ? entry->value : fallback;
}

bool ude_settings_get_bool(const ude_settings *settings, const char *key, bool fallback)
{
    const char *value = ude_settings_get(settings, key, NULL);

    if (value == NULL)
        return fallback;
    if (strcmp(value, "1") == 0 || strcmp(value, "true") == 0 || strcmp(value, "on") == 0)
        return true;
    if (strcmp(value, "0") == 0 || strcmp(value, "false") == 0 || strcmp(value, "off") == 0)
        return false;
    return fallback;
}

int ude_settings_get_int(const ude_settings *settings, const char *key, int fallback)
{
    const char *value = ude_settings_get(settings, key, NULL);
    int result = 0;
    int sign = 1;
    int index = 0;

    if (value == NULL || value[0] == '\0')
        return fallback;
    if (value[0] == '-') {
        sign = -1;
        index = 1;
    }
    if (value[index] == '\0')
        return fallback;
    while (value[index] != '\0') {
        if (value[index] < '0' || value[index] > '9')
            return fallback;
        result = result * 10 + (value[index] - '0');
        index++;
    }
    return result * sign;
}

bool ude_settings_set(ude_settings *settings, const char *key, const char *value)
{
    ude_settings_entry *entry;

    if (settings == NULL || key == NULL || key[0] == '\0' || value == NULL)
        return false;

    entry = find_entry(settings, key);
    if (entry == NULL) {
        if (settings->count >= UDE_SETTINGS_MAX_ENTRIES)
            return false;
        entry = &settings->entries[settings->count++];
        snprintf(entry->key, sizeof(entry->key), "%s", key);
        entry->value[0] = '\0';
    }
    snprintf(entry->value, sizeof(entry->value), "%s", value);
    settings->dirty = true;
    return true;
}

bool ude_settings_set_bool(ude_settings *settings, const char *key, bool value)
{
    return ude_settings_set(settings, key, value ? "1" : "0");
}

bool ude_settings_set_int(ude_settings *settings, const char *key, int value)
{
    char buffer[24];
    snprintf(buffer, sizeof(buffer), "%d", value);
    return ude_settings_set(settings, key, buffer);
}
