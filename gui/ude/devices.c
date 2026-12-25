/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_devices.h"

#include <stdio.h>
#include <string.h>

#include "ude/ude_platform.h"

void ude_devices_init(ude_device_registry *registry)
{
    if (registry == NULL)
        return;
    memset(registry, 0, sizeof(*registry));
}

int ude_devices_scan(ude_device_registry *registry, const char *root)
{
    ude_directory_entry entries[UDE_DIRECTORY_ENTRY_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};
    int count;

    if (registry == NULL || root == NULL || root[0] == '\0')
        return 0;

    registry->count = 0;
    snprintf(registry->scanned_root, sizeof(registry->scanned_root), "%s", root);
    count = ude_platform_list_directory(root, entries, UDE_DIRECTORY_ENTRY_CAPACITY, error,
                                        sizeof(error));
    if (count <= 0)
        return 0;

    for (int index = 0; index < count && registry->count < UDE_DEVICES_MAX; index++) {
        ude_device *device;

        if (!entries[index].is_directory || entries[index].is_link)
            continue;
        if (strcmp(entries[index].name, ".") == 0 || strcmp(entries[index].name, "..") == 0)
            continue;

        device = &registry->devices[registry->count];
        memset(device, 0, sizeof(*device));
        snprintf(device->name, sizeof(device->name), "%.39s", entries[index].name);
        if (!ude_platform_join_path(device->path, sizeof(device->path), root,
                                    entries[index].name))
            continue;
        device->accessible = true;
        device->removable = true;
        registry->count++;
    }
    return registry->count;
}

const ude_device *ude_devices_get(const ude_device_registry *registry, int index)
{
    if (registry == NULL || index < 0 || index >= registry->count)
        return NULL;
    return &registry->devices[index];
}

int ude_devices_count(const ude_device_registry *registry)
{
    return registry != NULL ? registry->count : 0;
}
