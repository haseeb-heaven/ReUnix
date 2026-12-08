/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_SETTINGS_H
#define UDE_SETTINGS_H

#include <stdbool.h>
#include <stddef.h>

#include "ude/ude_platform.h"

#define UDE_SETTINGS_KEY_CAPACITY 40
#define UDE_SETTINGS_VALUE_CAPACITY 96
#define UDE_SETTINGS_MAX_ENTRIES 48

typedef struct ude_settings_entry {
    char key[UDE_SETTINGS_KEY_CAPACITY];
    char value[UDE_SETTINGS_VALUE_CAPACITY];
} ude_settings_entry;

typedef struct ude_settings {
    ude_settings_entry entries[UDE_SETTINGS_MAX_ENTRIES];
    int count;
    char path[UDE_PATH_CAPACITY];
    bool dirty;
} ude_settings;

void ude_settings_init(ude_settings *settings, const char *path);
bool ude_settings_load(ude_settings *settings);
bool ude_settings_save(ude_settings *settings);
void ude_settings_reset(ude_settings *settings);

const char *ude_settings_get(const ude_settings *settings, const char *key,
                             const char *fallback);
bool ude_settings_get_bool(const ude_settings *settings, const char *key, bool fallback);
int ude_settings_get_int(const ude_settings *settings, const char *key, int fallback);
bool ude_settings_set(ude_settings *settings, const char *key, const char *value);
bool ude_settings_set_bool(ude_settings *settings, const char *key, bool value);
bool ude_settings_set_int(ude_settings *settings, const char *key, int value);

#endif
