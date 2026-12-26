/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_CATALOG_H
#define UDE_CATALOG_H

#include <stdbool.h>

#include "ude/ude_actions.h"
#include "ude/ude_types.h"

#define UDE_CATALOG_MAX_ENTRIES 32

typedef struct ude_app_catalog_entry {
    int identifier;
    const char *name;
    const char *short_name;
    const char *category;
    const char *glyph;
    ude_color color;
    ude_desktop_action action;
    bool pinned;
    const char *origin;
} ude_app_catalog_entry;

const ude_app_catalog_entry *ude_catalog_entries(void);
int ude_catalog_count(void);
const ude_app_catalog_entry *ude_catalog_by_identifier(int identifier);
const ude_app_catalog_entry *ude_catalog_by_action(ude_desktop_action action);
const char *ude_catalog_short_name(ude_desktop_action action);
const char *ude_catalog_origin(ude_desktop_action action);

#endif
