/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_widgets.h"

#include <string.h>

#define UDE_WIDGET_WIDTH 220
#define UDE_WIDGET_MARGIN 16
#define UDE_WIDGET_TOP 44
#define UDE_WIDGET_GAP 10

static int widget_height(ude_widget_kind kind)
{
    switch (kind) {
    case UDE_WIDGET_CLOCK:
        return 64;
    case UDE_WIDGET_SYSTEM:
        return 64;
    case UDE_WIDGET_SEARCH:
        return 32;
    case UDE_WIDGET_NOTES:
        return 96;
    default:
        return 48;
    }
}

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

const char *ude_widgets_description(ude_widget_kind kind)
{
    switch (kind) {
    case UDE_WIDGET_CLOCK:
        return "Time and session clock";
    case UDE_WIDGET_SYSTEM:
        return "Memory use and machine info";
    case UDE_WIDGET_NOTES:
        return "Sticky note on the desktop";
    case UDE_WIDGET_SEARCH:
        return "Launcher for apps and files";
    default:
        return "Desktop widget";
    }
}

const char *ude_widgets_glyph(ude_widget_kind kind)
{
    switch (kind) {
    case UDE_WIDGET_CLOCK:
        return "31";
    case UDE_WIDGET_SYSTEM:
        return "%%";
    case UDE_WIDGET_NOTES:
        return "No";
    case UDE_WIDGET_SEARCH:
        return "??";
    default:
        return "::";
    }
}

static void widget_layout_entry(ude_widget *widget, int x, int y, int width)
{
    widget->bounds = ude_rect_make(x, y, width, widget_height(widget->kind));
}

void ude_widgets_layout(ude_widget_registry *registry, int screen_width, int screen_height)
{
    int width;
    int x;
    int y;
    int bottom_limit;

    if (registry == NULL)
        return;
    if (screen_width < UDE_MIN_SCREEN_WIDTH)
        screen_width = UDE_MIN_SCREEN_WIDTH;
    if (screen_height < UDE_MIN_SCREEN_HEIGHT)
        screen_height = UDE_MIN_SCREEN_HEIGHT;

    width = UDE_WIDGET_WIDTH;
    if (width > screen_width - UDE_WIDGET_MARGIN * 2)
        width = screen_width - UDE_WIDGET_MARGIN * 2;
    if (width < 120)
        width = 120;

    x = screen_width - width - UDE_WIDGET_MARGIN;
    if (x < UDE_WIDGET_MARGIN)
        x = UDE_WIDGET_MARGIN;

    y = UDE_WIDGET_TOP;
    bottom_limit = screen_height - 36 - 8;
    for (int index = 0; index < registry->count; index++) {
        ude_widget *widget = &registry->widgets[index];
        int height = widget_height(widget->kind);
        if (y + height > bottom_limit && y > UDE_WIDGET_TOP)
            y = UDE_WIDGET_TOP;
        widget_layout_entry(widget, x, y, width);
        y += height + UDE_WIDGET_GAP;
    }
}

void ude_widgets_init(ude_widget_registry *registry, int screen_width)
{
    if (registry == NULL)
        return;
    memset(registry, 0, sizeof(*registry));

    registry->widgets[0].kind = UDE_WIDGET_CLOCK;
    registry->widgets[0].enabled = true;

    registry->widgets[1].kind = UDE_WIDGET_SYSTEM;
    registry->widgets[1].enabled = true;

    registry->widgets[2].kind = UDE_WIDGET_SEARCH;
    registry->widgets[2].enabled = true;

    registry->widgets[3].kind = UDE_WIDGET_NOTES;
    registry->widgets[3].enabled = false;

    registry->count = 4;
    ude_widgets_layout(registry, screen_width, screen_width * 3 / 4);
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

static ude_widget *ude_widgets_find_mutable(ude_widget_registry *registry, ude_widget_kind kind)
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
    widget = ude_widgets_find_mutable(registry, kind);
    if (widget != NULL) {
        widget->enabled = enabled;
        return true;
    }
    if (!enabled || registry->count >= UDE_WIDGET_MAX)
        return false;
    widget = &registry->widgets[registry->count++];
    memset(widget, 0, sizeof(*widget));
    widget->kind = kind;
    widget->enabled = true;
    return true;
}

bool ude_widgets_is_enabled(const ude_widget_registry *registry, ude_widget_kind kind)
{
    const ude_widget *widget = ude_widgets_find(registry, kind);
    return widget != NULL && widget->enabled;
}

bool ude_widgets_toggle(ude_widget_registry *registry, ude_widget_kind kind)
{
    const ude_widget *widget = ude_widgets_find(registry, kind);
    return ude_widgets_set_enabled(registry, kind, widget == NULL || !widget->enabled);
}

const ude_widget *ude_widgets_at_point(const ude_widget_registry *registry, int x, int y)
{
    if (registry == NULL)
        return NULL;
    /* Later widgets are drawn on top, so hit-test them first. */
    for (int index = registry->count - 1; index >= 0; index--) {
        const ude_widget *widget = &registry->widgets[index];
        if (widget->enabled && ude_rect_contains(widget->bounds, x, y))
            return widget;
    }
    return NULL;
}

bool ude_widgets_move(ude_widget_registry *registry, ude_widget_kind kind, int x, int y)
{
    ude_widget *widget = ude_widgets_find_mutable(registry, kind);
    if (widget == NULL)
        return false;
    widget->bounds.x = x;
    widget->bounds.y = y;
    return true;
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
