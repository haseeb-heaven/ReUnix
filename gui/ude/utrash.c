/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/utrash.h"

#include <stdio.h>
#include <string.h>

#include "ude/ude_platform.h"

#define UTRASH_INDEX_NAME ".trash_index"
#define UTRASH_BACKUP_NAME ".trash_index.bak"
#define UTRASH_INDEX_CAPACITY 8192

static bool index_path(const char *trash_dir, char *path, size_t capacity)
{
    return ude_platform_join_path(path, capacity, trash_dir, UTRASH_INDEX_NAME);
}

/* Returns 0 with the length in *out_length, or -1 when the file is missing. */
static int read_file_into(const char *path, char *buffer, size_t capacity, size_t *out_length)
{
    char error[UDE_ERROR_CAPACITY];

    buffer[0] = '\0';
    *out_length = 0;
    if (!ude_platform_read_file(path, buffer, capacity - 1, out_length, error, sizeof(error))) {
        buffer[0] = '\0';
        *out_length = 0;
        return -1;
    }
    buffer[*out_length] = '\0';
    return 0;
}

static size_t read_index(const char *trash_dir, char *buffer, size_t capacity)
{
    char path[UDE_PATH_CAPACITY];
    char backup[UDE_PATH_CAPACITY];
    size_t length;

    if (!index_path(trash_dir, path, sizeof(path))) {
        buffer[0] = '\0';
        return 0;
    }
    if (read_file_into(path, buffer, capacity, &length) == 0) {
        return length;
    }
    if (ude_platform_join_path(backup, sizeof(backup), trash_dir, UTRASH_BACKUP_NAME) &&
        read_file_into(backup, buffer, capacity, &length) == 0) {
        /* Recover the previous index if a write was interrupted. */
        return length;
    }
    return 0;
}

static bool write_index(const char *trash_dir, const char *data, size_t length)
{
    char path[UDE_PATH_CAPACITY];
    char backup[UDE_PATH_CAPACITY];
    char previous[UTRASH_INDEX_CAPACITY];
    char error[UDE_ERROR_CAPACITY];
    size_t previous_length;

    if (!index_path(trash_dir, path, sizeof(path))) {
        return false;
    }
    (void)read_file_into(path, previous, sizeof(previous), &previous_length);
    if (previous_length > 0 &&
        ude_platform_join_path(backup, sizeof(backup), trash_dir, UTRASH_BACKUP_NAME)) {
        (void)ude_platform_write_file(backup, previous, previous_length, error, sizeof(error));
    }
    return ude_platform_write_file(path, data, length, error, sizeof(error));
}

static int name_matches(const char *line, const char *name)
{
    size_t length = strlen(name);

    return strncmp(line, name, length) == 0 && line[length] == '\t';
}

bool utrash_record(const char *trash_dir, const char *name, const char *original_path,
                   char *error, size_t error_capacity)
{
    char buffer[UTRASH_INDEX_CAPACITY];
    char rebuilt[UTRASH_INDEX_CAPACITY];
    size_t rebuilt_length = 0;
    size_t position = 0;
    int written;

    if (trash_dir == NULL || name == NULL || original_path == NULL ||
        !ude_platform_is_simple_name(name)) {
        snprintf(error, error_capacity, "Invalid trash metadata");
        return false;
    }
    (void)read_index(trash_dir, buffer, sizeof(buffer));
    while (buffer[position] != '\0') {
        char *end = strchr(buffer + position, '\n');
        size_t length = end != NULL ? (size_t)(end - (buffer + position)) : strlen(buffer + position);

        if (!name_matches(buffer + position, name) &&
            rebuilt_length + length + 1 < sizeof(rebuilt)) {
            memcpy(rebuilt + rebuilt_length, buffer + position, length);
            rebuilt_length += length;
            rebuilt[rebuilt_length++] = '\n';
        }
        position += length;
        if (buffer[position] == '\n') {
            position++;
        }
    }
    written = snprintf(rebuilt + rebuilt_length, sizeof(rebuilt) - rebuilt_length, "%s\t%s\n",
                       name, original_path);
    if (written < 0 || rebuilt_length + (size_t)written >= sizeof(rebuilt)) {
        snprintf(error, error_capacity, "Trash index is full");
        return false;
    }
    rebuilt_length += (size_t)written;
    if (!write_index(trash_dir, rebuilt, rebuilt_length)) {
        snprintf(error, error_capacity, "Cannot write the trash index");
        return false;
    }
    return true;
}

bool utrash_lookup(const char *trash_dir, const char *name, char *original_path, size_t capacity)
{
    char buffer[UTRASH_INDEX_CAPACITY];
    size_t position = 0;

    if (trash_dir == NULL || name == NULL || original_path == NULL || capacity == 0) {
        return false;
    }
    (void)read_index(trash_dir, buffer, sizeof(buffer));
    while (buffer[position] != '\0') {
        char *end = strchr(buffer + position, '\n');
        size_t length = end != NULL ? (size_t)(end - (buffer + position)) : strlen(buffer + position);

        if (name_matches(buffer + position, name)) {
            const char *value = buffer + position + strlen(name) + 1;
            size_t value_length = length - strlen(name) - 1;
            if (value_length >= capacity) {
                value_length = capacity - 1;
            }
            memcpy(original_path, value, value_length);
            original_path[value_length] = '\0';
            return true;
        }
        position += length;
        if (buffer[position] == '\n') {
            position++;
        }
    }
    return false;
}

bool utrash_forget(const char *trash_dir, const char *name)
{
    char buffer[UTRASH_INDEX_CAPACITY];
    char rebuilt[UTRASH_INDEX_CAPACITY];
    size_t rebuilt_length = 0;
    size_t position = 0;

    if (trash_dir == NULL || name == NULL) {
        return false;
    }
    (void)read_index(trash_dir, buffer, sizeof(buffer));
    while (buffer[position] != '\0') {
        char *end = strchr(buffer + position, '\n');
        size_t length = end != NULL ? (size_t)(end - (buffer + position)) : strlen(buffer + position);

        if (!name_matches(buffer + position, name) &&
            rebuilt_length + length + 1 < sizeof(rebuilt)) {
            memcpy(rebuilt + rebuilt_length, buffer + position, length);
            rebuilt_length += length;
            rebuilt[rebuilt_length++] = '\n';
        }
        position += length;
        if (buffer[position] == '\n') {
            position++;
        }
    }
    return write_index(trash_dir, rebuilt, rebuilt_length);
}

bool utrash_restore(const char *trash_dir, const char *name, const char *fallback_dir,
                    char *error, size_t error_capacity)
{
    char source[UDE_PATH_CAPACITY];
    char destination[UDE_PATH_CAPACITY];
    char parent[UDE_PATH_CAPACITY];
    ude_path_information information;

    if (trash_dir == NULL || name == NULL || !ude_platform_is_simple_name(name)) {
        snprintf(error, error_capacity, "Invalid trash entry");
        return false;
    }
    if (!utrash_lookup(trash_dir, name, destination, sizeof(destination))) {
        if (fallback_dir == NULL ||
            !ude_platform_join_path(destination, sizeof(destination), fallback_dir, name)) {
            snprintf(error, error_capacity, "No restore location recorded");
            return false;
        }
    }
    if (!ude_platform_join_path(source, sizeof(source), trash_dir, name)) {
        snprintf(error, error_capacity, "Trash path is too long");
        return false;
    }
    if (!ude_platform_parent_path(destination, parent, sizeof(parent))) {
        snprintf(error, error_capacity, "Restore path is too long");
        return false;
    }
    if (!ude_platform_get_path_information(parent, &information, error, error_capacity)) {
        snprintf(error, error_capacity, "Original directory no longer exists: %s", parent);
        return false;
    }
    if (ude_platform_get_path_information(destination, &information, error, error_capacity)) {
        snprintf(error, error_capacity, "Destination exists: %s", destination);
        return false;
    }
    if (!ude_platform_rename_path(source, destination, error, error_capacity)) {
        return false;
    }
    (void)utrash_forget(trash_dir, name);
    return true;
}
