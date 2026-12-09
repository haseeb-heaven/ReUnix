/* ReUnix project code; not part of original Research Unix V7.
 *
 * Pure path and command-line helpers shared by the desktop applications.
 * These have no kernel dependency so they are also covered by host tests.
 */

#include <stddef.h>
#include <string.h>

#include "mw/mw_shellutil.h"

static int is_separator(char ch)
{
    return ch == '/';
}

static int is_space(char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
}

static int is_dot_segment(const char *segment, size_t length)
{
    return length == 1 && segment[0] == '.';
}

static int is_dotdot_segment(const char *segment, size_t length)
{
    return length == 2 && segment[0] == '.' && segment[1] == '.';
}

void mw_path_normalize(char *path, size_t capacity)
{
    char result[MW_PATH_MAX];
    size_t length = 0;
    const char *cursor;

    if (path == NULL || capacity == 0)
        return;
    if (capacity > sizeof(result))
        capacity = sizeof(result);

    result[length++] = '/';
    cursor = path;
    while (*cursor != '\0') {
        const char *segment;
        size_t segment_length;

        while (is_separator(*cursor))
            cursor++;
        if (*cursor == '\0')
            break;
        segment = cursor;
        while (*cursor != '\0' && !is_separator(*cursor))
            cursor++;
        segment_length = (size_t)(cursor - segment);

        if (is_dot_segment(segment, segment_length))
            continue;
        if (is_dotdot_segment(segment, segment_length)) {
            while (length > 1 && result[length - 1] != '/')
                length--;
            if (length > 1)
                length--;
            continue;
        }
        if (length > 1)
            result[length++] = '/';
        if (length + segment_length >= sizeof(result))
            segment_length = sizeof(result) - 1 - length;
        memcpy(result + length, segment, segment_length);
        length += segment_length;
    }
    if (length == 0) {
        result[length++] = '/';
    }
    result[length] = '\0';
    if (length >= capacity)
        length = capacity - 1;
    memcpy(path, result, length);
    path[length] = '\0';
}

void mw_path_join(char *out, size_t capacity, const char *cwd, const char *name)
{
    size_t used;
    size_t index;

    if (out == NULL || capacity == 0)
        return;
    out[0] = '\0';
    if (name == NULL)
        name = "";
    if (name[0] == '/' || cwd == NULL || cwd[0] == '\0') {
        used = 0;
        for (index = 0; name[index] != '\0' && used + 1 < capacity; index++)
            out[used++] = name[index];
        out[used] = '\0';
        mw_path_normalize(out, capacity);
        return;
    }

    used = 0;
    for (index = 0; cwd[index] != '\0' && used + 1 < capacity; index++)
        out[used++] = cwd[index];
    if (used == 0 || out[used - 1] != '/') {
        if (used + 1 < capacity)
            out[used++] = '/';
    }
    for (index = 0; name[index] != '\0' && used + 1 < capacity; index++)
        out[used++] = name[index];
    out[used] = '\0';
    mw_path_normalize(out, capacity);
}

const char *mw_path_basename(const char *path)
{
    const char *name;
    const char *cursor;

    if (path == NULL)
        return "";
    name = path;
    for (cursor = path; *cursor != '\0'; cursor++) {
        if (*cursor == '/')
            name = cursor + 1;
    }
    return name;
}

int mw_parse_args(char *line, char **argv, int max_args)
{
    int count = 0;
    char *cursor = line;

    if (line == NULL || argv == NULL || max_args <= 0)
        return 0;
    while (*cursor != '\0') {
        while (is_space(*cursor))
            *cursor++ = '\0';
        if (*cursor == '\0')
            break;
        if (count >= max_args)
            return -1;
        argv[count++] = cursor;
        while (*cursor != '\0' && !is_space(*cursor))
            cursor++;
    }
    return count;
}
