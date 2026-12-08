/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_MONITOR_H
#define UDE_MONITOR_H

#include <stdbool.h>

#include "ude/ude_types.h"

#define UDE_MAX_MONITORS 4

typedef struct ude_monitor {
    bool connected;
    char name[32];
    ude_rect bounds;
    int width;
    int height;
    int refresh_hz;
    int rotation;
    int workspace;
} ude_monitor;

typedef struct ude_display_layout {
    ude_monitor monitors[UDE_MAX_MONITORS];
    int count;
    int primary;
} ude_display_layout;

void ude_monitors_init(ude_display_layout *layout, int width, int height);
int ude_monitors_add(ude_display_layout *layout, const char *name, int x, int y, int width,
                     int height, int refresh_hz);
bool ude_monitors_remove(ude_display_layout *layout, int index);
bool ude_monitors_set_primary(ude_display_layout *layout, int index);
bool ude_monitors_set_resolution(ude_monitor *monitor, int width, int height, int refresh_hz);
bool ude_monitors_set_rotation(ude_monitor *monitor, int rotation);
bool ude_monitors_arrange_horizontal(ude_display_layout *layout);
int ude_monitors_at(const ude_display_layout *layout, int x, int y);
bool ude_monitor_mode_supported(int width, int height, int refresh_hz);
const ude_monitor *ude_monitors_primary(const ude_display_layout *layout);

#endif
