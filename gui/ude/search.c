/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_search.h"

#include <stdio.h>
#include <string.h>

static bool contains_insensitive(const char *text, const char *needle)
{
    size_t needle_length;

    if (needle == NULL || needle[0] == '\0')
        return true;
    needle_length = strlen(needle);
    for (size_t start = 0; text[start] != '\0'; start++) {
        size_t index = 0;
        while (index < needle_length && text[start + index] != '\0') {
            char left = text[start + index];
            char right = needle[index];
            if (left >= 'A' && left <= 'Z')
                left = (char)(left - 'A' + 'a');
            if (right >= 'A' && right <= 'Z')
                right = (char)(right - 'A' + 'a');
            if (left != right)
                break;
            index++;
        }
        if (index == needle_length)
            return true;
    }
    return false;
}

void ude_search_init(ude_search_state *state)
{
    if (state == NULL)
        return;
    memset(state, 0, sizeof(*state));
}

#define UDE_SEARCH_DIR_BATCH 48
#define UDE_SEARCH_MAX_SCAN 256

static void search_directory(ude_search_state *state, const char *directory, const char *query,
                             int depth, int max_depth, int max_results)
{
    ude_directory_entry entries[UDE_SEARCH_DIR_BATCH];
    char error[UDE_ERROR_CAPACITY] = {0};
    int count;

    if (state->count >= max_results || depth > max_depth ||
        state->scanned >= UDE_SEARCH_MAX_SCAN)
        return;

    count = ude_platform_list_directory(directory, entries, UDE_SEARCH_DIR_BATCH, error,
                                        sizeof(error));
    if (count <= 0)
        return;

    for (int index = 0;
         index < count && state->count < max_results && state->scanned < UDE_SEARCH_MAX_SCAN;
         index++) {
        char path[UDE_PATH_CAPACITY];

        if (strcmp(entries[index].name, ".") == 0 || strcmp(entries[index].name, "..") == 0)
            continue;
        if (entries[index].is_link)
            continue;
        if (!ude_platform_join_path(path, sizeof(path), directory, entries[index].name))
            continue;
        state->scanned++;

        if (contains_insensitive(entries[index].name, query)) {
            ude_search_result *result = &state->results[state->count++];
            snprintf(result->path, sizeof(result->path), "%s", path);
            result->is_directory = entries[index].is_directory;
        }

        if (entries[index].is_directory && depth < max_depth &&
            strcmp(entries[index].name, "vendor") != 0 &&
            strcmp(entries[index].name, "build") != 0 &&
            strcmp(entries[index].name, "dev") != 0 &&
            strcmp(entries[index].name, "tmp") != 0 &&
            strcmp(entries[index].name, "proc") != 0)
            search_directory(state, path, query, depth + 1, max_depth, max_results);
    }
}

int ude_search_run(ude_search_state *state, const char *root, const char *query, int max_depth,
                   int max_results)
{
    if (state == NULL || root == NULL || root[0] == '\0')
        return 0;
    if (max_depth < 0)
        max_depth = 0;
    if (max_results < 1 || max_results > UDE_SEARCH_MAX_RESULTS)
        max_results = UDE_SEARCH_MAX_RESULTS;

    state->count = 0;
    state->scanned = 0;
    search_directory(state, root, query, 0, max_depth, max_results);
    return state->count;
}

void ude_recent_init(ude_recent_files *recent, const char *storage_path)
{
    if (recent == NULL)
        return;
    memset(recent, 0, sizeof(*recent));
    if (storage_path != NULL)
        snprintf(recent->storage_path, sizeof(recent->storage_path), "%s", storage_path);
}

bool ude_recent_add(ude_recent_files *recent, const char *path)
{
    if (recent == NULL || path == NULL || path[0] == '\0')
        return false;

    for (int index = 0; index < recent->count; index++) {
        if (strcmp(recent->paths[index], path) == 0) {
            for (int move = index; move > 0; move--)
                memcpy(recent->paths[move], recent->paths[move - 1], UDE_PATH_CAPACITY);
            snprintf(recent->paths[0], UDE_PATH_CAPACITY, "%s", path);
            return true;
        }
    }

    if (recent->count >= UDE_RECENT_MAX)
        recent->count = UDE_RECENT_MAX - 1;
    for (int index = recent->count; index > 0; index--)
        memcpy(recent->paths[index], recent->paths[index - 1], UDE_PATH_CAPACITY);
    snprintf(recent->paths[0], UDE_PATH_CAPACITY, "%s", path);
    recent->count++;
    return true;
}

bool ude_recent_load(ude_recent_files *recent)
{
    char buffer[UDE_RECENT_MAX * (UDE_PATH_CAPACITY + 1)];
    char error[UDE_ERROR_CAPACITY] = {0};
    size_t length = 0;
    size_t position = 0;

    if (recent == NULL || recent->storage_path[0] == '\0')
        return false;
    if (!ude_platform_read_file(recent->storage_path, buffer, sizeof(buffer), &length, error,
                                sizeof(error)))
        return false;

    buffer[length] = '\0';
    recent->count = 0;
    while (position < length && recent->count < UDE_RECENT_MAX) {
        size_t start = position;
        while (position < length && buffer[position] != '\n')
            position++;
        buffer[position] = '\0';
        if (position > start)
            snprintf(recent->paths[recent->count++], UDE_PATH_CAPACITY, "%s", buffer + start);
        if (position < length)
            position++;
    }
    return true;
}

bool ude_recent_save(ude_recent_files *recent)
{
    char buffer[UDE_RECENT_MAX * (UDE_PATH_CAPACITY + 1)];
    char error[UDE_ERROR_CAPACITY] = {0};
    size_t used = 0;

    if (recent == NULL || recent->storage_path[0] == '\0')
        return false;

    for (int index = 0; index < recent->count; index++) {
        int written = snprintf(buffer + used, sizeof(buffer) - used, "%s\n",
                               recent->paths[index]);
        if (written < 0 || (size_t)written >= sizeof(buffer) - used)
            return false;
        used += (size_t)written;
    }
    return ude_platform_write_file(recent->storage_path, buffer, used, error, sizeof(error));
}

const char *ude_recent_get(const ude_recent_files *recent, int index)
{
    if (recent == NULL || index < 0 || index >= recent->count)
        return NULL;
    return recent->paths[index];
}

int ude_recent_count(const ude_recent_files *recent)
{
    return recent != NULL ? recent->count : 0;
}

void ude_recent_clear(ude_recent_files *recent)
{
    if (recent == NULL)
        return;
    recent->count = 0;
}
