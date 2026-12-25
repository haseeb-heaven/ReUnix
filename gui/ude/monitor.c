/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_monitor.h"

#include <stdio.h>
#include <string.h>

typedef struct supported_mode {
    int width;
    int height;
    int refresh_hz;
} supported_mode;

static const supported_mode supported_modes[] = {
    {640, 480, 60},  {800, 600, 60},   {1024, 768, 60}, {1280, 720, 60},
    {1280, 1024, 60}, {1440, 900, 60}, {1600, 900, 60}, {1920, 1080, 60},
};

void ude_monitors_init(ude_display_layout *layout, int width, int height)
{
    if (layout == NULL)
        return;

    memset(layout, 0, sizeof(*layout));
    layout->count = 1;
    layout->primary = 0;
    layout->monitors[0].connected = true;
    snprintf(layout->monitors[0].name, sizeof(layout->monitors[0].name), "UDE Display 1");
    layout->monitors[0].bounds = ude_rect_make(0, 0, width, height);
    layout->monitors[0].width = width;
    layout->monitors[0].height = height;
    layout->monitors[0].refresh_hz = 60;
    layout->monitors[0].rotation = 0;
    layout->monitors[0].workspace = 0;
}

bool ude_monitor_mode_supported(int width, int height, int refresh_hz)
{
    for (size_t index = 0; index < sizeof(supported_modes) / sizeof(supported_modes[0]);
         index++) {
        if (supported_modes[index].width == width && supported_modes[index].height == height &&
            (refresh_hz <= 0 || supported_modes[index].refresh_hz == refresh_hz))
            return true;
    }
    return false;
}

int ude_monitors_add(ude_display_layout *layout, const char *name, int x, int y, int width,
                     int height, int refresh_hz)
{
    ude_monitor *monitor;

    if (layout == NULL || layout->count >= UDE_MAX_MONITORS || width <= 0 || height <= 0)
        return -1;

    monitor = &layout->monitors[layout->count];
    memset(monitor, 0, sizeof(*monitor));
    monitor->connected = true;
    snprintf(monitor->name, sizeof(monitor->name), "%s",
             name != NULL && name[0] != '\0' ? name : "UDE Display");
    monitor->bounds = ude_rect_make(x, y, width, height);
    monitor->width = width;
    monitor->height = height;
    monitor->refresh_hz = refresh_hz > 0 ? refresh_hz : 60;
    monitor->rotation = 0;
    monitor->workspace = layout->count;
    layout->count++;
    return layout->count - 1;
}

bool ude_monitors_remove(ude_display_layout *layout, int index)
{
    if (layout == NULL || index <= 0 || index >= layout->count)
        return false;

    for (int move = index; move + 1 < layout->count; move++)
        layout->monitors[move] = layout->monitors[move + 1];
    layout->count--;
    if (layout->primary >= layout->count)
        layout->primary = layout->count > 0 ? layout->count - 1 : 0;
    return true;
}

bool ude_monitors_set_primary(ude_display_layout *layout, int index)
{
    if (layout == NULL || index < 0 || index >= layout->count)
        return false;
    layout->primary = index;
    return true;
}

bool ude_monitors_set_resolution(ude_monitor *monitor, int width, int height, int refresh_hz)
{
    if (monitor == NULL || width <= 0 || height <= 0)
        return false;
    if (!ude_monitor_mode_supported(width, height, refresh_hz))
        return false;

    monitor->width = width;
    monitor->height = height;
    monitor->refresh_hz = refresh_hz > 0 ? refresh_hz : 60;
    if (monitor->rotation == 90 || monitor->rotation == 270) {
        monitor->bounds.width = height;
        monitor->bounds.height = width;
    } else {
        monitor->bounds.width = width;
        monitor->bounds.height = height;
    }
    return true;
}

bool ude_monitors_set_rotation(ude_monitor *monitor, int rotation)
{
    if (monitor == NULL)
        return false;
    if (rotation != 0 && rotation != 90 && rotation != 180 && rotation != 270)
        return false;

    monitor->rotation = rotation;
    if (rotation == 90 || rotation == 270) {
        monitor->bounds.width = monitor->height;
        monitor->bounds.height = monitor->width;
    } else {
        monitor->bounds.width = monitor->width;
        monitor->bounds.height = monitor->height;
    }
    return true;
}

bool ude_monitors_arrange_horizontal(ude_display_layout *layout)
{
    int next_x = 0;

    if (layout == NULL || layout->count < 1)
        return false;

    for (int index = 0; index < layout->count; index++) {
        layout->monitors[index].bounds.x = next_x;
        layout->monitors[index].bounds.y = 0;
        next_x += layout->monitors[index].bounds.width;
    }
    return true;
}

int ude_monitors_at(const ude_display_layout *layout, int x, int y)
{
    if (layout == NULL)
        return -1;

    for (int index = 0; index < layout->count; index++) {
        if (ude_rect_contains(layout->monitors[index].bounds, x, y))
            return index;
    }
    return -1;
}

const ude_monitor *ude_monitors_primary(const ude_display_layout *layout)
{
    if (layout == NULL || layout->count == 0 || layout->primary < 0 ||
        layout->primary >= layout->count)
        return NULL;
    return &layout->monitors[layout->primary];
}
