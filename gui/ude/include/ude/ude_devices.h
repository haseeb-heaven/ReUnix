/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_DEVICES_H
#define UDE_DEVICES_H

#include <stdbool.h>

#include "ude/ude_platform.h"

#define UDE_DEVICES_MAX 16
#define UDE_DEVICE_NAME_CAPACITY 40

typedef struct ude_device {
    char name[UDE_DEVICE_NAME_CAPACITY];
    char path[UDE_PATH_CAPACITY];
    bool accessible;
    bool removable;
} ude_device;

typedef struct ude_device_registry {
    ude_device devices[UDE_DEVICES_MAX];
    int count;
    char scanned_root[UDE_PATH_CAPACITY];
} ude_device_registry;

void ude_devices_init(ude_device_registry *registry);
int ude_devices_scan(ude_device_registry *registry, const char *root);
const ude_device *ude_devices_get(const ude_device_registry *registry, int index);
int ude_devices_count(const ude_device_registry *registry);

#endif
