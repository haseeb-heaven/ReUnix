/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_WIDGETS_H
#define UDE_WIDGETS_H

#include <stdbool.h>

#include "ude/ude_types.h"

#define UDE_WIDGET_MAX 8

typedef enum ude_widget_kind {
    UDE_WIDGET_CLOCK = 0,
    UDE_WIDGET_SYSTEM,
    UDE_WIDGET_NOTES,
    UDE_WIDGET_SEARCH
} ude_widget_kind;

typedef struct ude_widget {
    bool enabled;
    ude_widget_kind kind;
    ude_rect bounds;
    int monitor;
} ude_widget;

typedef struct ude_widget_registry {
    ude_widget widgets[UDE_WIDGET_MAX];
    int count;
} ude_widget_registry;

void ude_widgets_init(ude_widget_registry *registry, int screen_width);
void ude_widgets_layout(ude_widget_registry *registry, int screen_width, int screen_height);
bool ude_widgets_toggle(ude_widget_registry *registry, ude_widget_kind kind);
bool ude_widgets_set_enabled(ude_widget_registry *registry, ude_widget_kind kind, bool enabled);
bool ude_widgets_is_enabled(const ude_widget_registry *registry, ude_widget_kind kind);
const ude_widget *ude_widgets_find(const ude_widget_registry *registry, ude_widget_kind kind);
const ude_widget *ude_widgets_at_point(const ude_widget_registry *registry, int x, int y);
bool ude_widgets_move(ude_widget_registry *registry, ude_widget_kind kind, int x, int y);
int ude_widgets_enabled_count(const ude_widget_registry *registry);
const char *ude_widgets_name(ude_widget_kind kind);
const char *ude_widgets_description(ude_widget_kind kind);
const char *ude_widgets_glyph(ude_widget_kind kind);

#endif
