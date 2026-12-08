/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_widgets.h"

#include <string.h>

const char *ude_widgets_name(ude_widget_kind kind)
{
    switch (kind) {
    case UDE_WIDGET_CLOCK:
        return "Clock";
    case UDE_WIDGET_SYSTEM:
        return "System Monitor";
    case UDE_WIDGET_NOTES:
        return "Notes";
    case UDE_WIDGET_SEARCH:
        return "Search";
    default:
        return "Widget";
    }
}

void ude_widgets_init(ude_widget_registry *registry, int screen_width)
{
    int x = screen_width - 220;

    if (registry == NULL)
        return;
    memset(registry, 0, sizeof(*registry));

    registry->widgets[0].kind = UDE_WIDGET_CLOCK;
    registry->widgets[0].enabled = true;
    registry->widgets[0].bounds = ude_rect_make(x, 40, 200, 54);
    registry->widgets[0].monitor = 0;

    registry->widgets[1].kind = UDE_WIDGET_SYSTEM;
    registry->widgets[1].enabled = true;
    registry->widgets[1].bounds = ude_rect_make(x, 102, 200, 54);
    registry->widgets[1].monitor = 0;

    registry->widgets[2].kind = UDE_WIDGET_SEARCH;
    registry->widgets[2].enabled = true;
    registry->widgets[2].bounds = ude_rect_make(x, 164, 200, 30);
    registry->widgets[2].monitor = 0;

    registry->widgets[3].kind = UDE_WIDGET_NOTES;
    registry->widgets[3].enabled = false;
    registry->widgets[3].bounds = ude_rect_make(x, 200, 200, 72);
    registry->widgets[3].monitor = 0;

    registry->count = 4;
}

const ude_widget *ude_widgets_find(const ude_widget_registry *registry, ude_widget_kind kind)
{
    if (registry == NULL)
        return NULL;
    for (int index = 0; index < registry->count; index++) {
        if (registry->widgets[index].kind == kind)
            return &registry->widgets[index];
    }
    return NULL;
}

bool ude_widgets_set_enabled(ude_widget_registry *registry, ude_widget_kind kind, bool enabled)
{
    ude_widget *widget;

    if (registry == NULL)
        return false;
    for (int index = 0; index < registry->count; index++) {
        widget = &registry->widgets[index];
        if (widget->kind == kind) {
            widget->enabled = enabled;
            return true;
        }
    }
    if (!enabled || registry->count >= UDE_WIDGET_MAX)
        return false;
    widget = &registry->widgets[registry->count++];
    memset(widget, 0, sizeof(*widget));
    widget->kind = kind;
    widget->enabled = true;
    widget->bounds = ude_rect_make(20, 40 + registry->count * 60, 180, 54);
    return true;
}

bool ude_widgets_toggle(ude_widget_registry *registry, ude_widget_kind kind)
{
    const ude_widget *widget = ude_widgets_find(registry, kind);
    return ude_widgets_set_enabled(registry, kind, widget == NULL || !widget->enabled);
}

int ude_widgets_enabled_count(const ude_widget_registry *registry)
{
    int count = 0;

    if (registry == NULL)
        return 0;
    for (int index = 0; index < registry->count; index++) {
        if (registry->widgets[index].enabled)
            count++;
    }
    return count;
}
