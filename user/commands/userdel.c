/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 userdel(1) for ReUnix's V7 account database. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <v7_auth.h>

#define ACCOUNT_FILE_CAPACITY 8192
#define ACCOUNT_LINE 256

static const char *etc_dir(void)
{
    const char *value = getenv("REUNIX_ETC");
    return (value != NULL && value[0] != '\0') ? value : "/etc";
}

static int read_file(const char *path, char *buffer, size_t capacity)
{
    FILE *fp = fopen(path, "r");
    size_t length = 0;
    int ch;

    if (fp == NULL) {
        buffer[0] = '\0';
        return -1;
    }
    while ((ch = fgetc(fp)) != EOF && length + 1 < capacity) {
        buffer[length++] = (char)ch;
    }
    fclose(fp);
    buffer[length] = '\0';
    return (int)length;
}

static int write_file(const char *path, const char *buffer, size_t length)
{
    char backup[ACCOUNT_LINE + 64];
    FILE *fp;

    snprintf(backup, sizeof(backup), "%s.bak", path);
    fp = fopen(backup, "w");
    if (fp != NULL) {
        fwrite(buffer, 1, length, fp);
        fclose(fp);
    }
    fp = fopen(path, "w");
    if (fp == NULL) {
        return -1;
    }
    if (fwrite(buffer, 1, length, fp) != length) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    return 0;
}

static int line_field(const char *line, int field, int *value)
{
    const char *cursor = line;

    for (int i = 0; i < field; i++) {
        cursor = strchr(cursor, ':');
        if (cursor == NULL) {
            return 0;
        }
        cursor++;
    }
    *value = atoi(cursor);
    return 1;
}

static int uid_zero_count(const char *database)
{
    const char *cursor = database;
    int count = 0;

    while (*cursor != '\0') {
        const char *end = strchr(cursor, '\n');
        size_t length = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
        char line[ACCOUNT_LINE];
        int uid = -1;

        if (length >= sizeof(line)) {
            length = sizeof(line) - 1;
        }
        memcpy(line, cursor, length);
        line[length] = '\0';
        if (line_field(line, 2, &uid) && uid == 0) {
            count++;
        }
        cursor += length;
        if (*cursor == '\n') {
            cursor++;
        }
    }
    return count;
}

static int line_name_is(const char *line, const char *name)
{
    size_t length = strlen(name);

    return strncmp(line, name, length) == 0 && line[length] == ':';
}

/* Copy one line, dropping `name` from the comma-separated member list of
 * field 3. Commas are kept only between the members that remain. */
static size_t filter_group_line(const char *line, size_t length, const char *name,
                                char *out, size_t capacity)
{
    size_t out_length = 0;
    size_t member_start = 0;
    size_t member_end;
    int field = 0;
    size_t name_length = strlen(name);

    for (size_t i = 0; i < length; i++) {
        if (line[i] == ':') {
            field++;
            if (field == 3) {
                member_start = i + 1;
                break;
            }
        }
    }
    if (field != 3) {
        if (length >= capacity) {
            length = capacity - 1;
        }
        memcpy(out, line, length);
        out[length] = '\0';
        return length;
    }
    member_end = member_start;
    while (member_end < length && line[member_end] != ':' && line[member_end] != '\n') {
        member_end++;
    }
    if (member_start >= capacity) {
        member_start = capacity - 1;
    }
    memcpy(out, line, member_start);
    out_length = member_start;

    {
        size_t position = member_start;
        int kept = 0;
        while (position < member_end) {
            size_t token_end = position;
            int keep;
            while (token_end < member_end && line[token_end] != ',') {
                token_end++;
            }
            keep = !(token_end - position == name_length &&
                     strncmp(line + position, name, name_length) == 0);
            if (keep && out_length + (kept > 0 ? 1 : 0) + (token_end - position) + 1 < capacity) {
                if (kept > 0) {
                    out[out_length++] = ',';
                }
                memcpy(out + out_length, line + position, token_end - position);
                out_length += token_end - position;
                kept++;
            }
            position = token_end + (token_end < member_end ? 1 : 0);
        }
    }
    while (member_end < length && out_length + 1 < capacity) {
        out[out_length++] = line[member_end++];
    }
    out[out_length] = '\0';
    return out_length;
}

static size_t filter_accounts(const char *database, const char *name, int remove_whole_line,
                              char *out, size_t capacity)
{
    const char *cursor = database;
    size_t out_length = 0;

    while (*cursor != '\0' && out_length + 1 < capacity) {
        const char *end = strchr(cursor, '\n');
        size_t length = end != NULL ? (size_t)(end - cursor) + 1 : strlen(cursor);
        char line[ACCOUNT_LINE];

        if (length >= sizeof(line)) {
            length = sizeof(line) - 1;
        }
        memcpy(line, cursor, length);
        line[length] = '\0';
        if (remove_whole_line && line_name_is(line, name)) {
            /* drop the entry */
        } else if (!remove_whole_line) {
            out_length += filter_group_line(line, length, name, out + out_length,
                                            capacity - out_length);
        } else {
            size_t copy = length < capacity - out_length ? length : capacity - out_length - 1;
            memcpy(out + out_length, line, copy);
            out_length += copy;
        }
        cursor += length;
    }
    out[out_length] = '\0';
    return out_length;
}

int main(int argc, char **argv)
{
    char passwd_path[ACCOUNT_LINE];
    char group_path[ACCOUNT_LINE];
    char database[ACCOUNT_FILE_CAPACITY];
    char updated[ACCOUNT_FILE_CAPACITY];
    const char *name;
    size_t length;
    int found = 0;

    if (argc != 2 || argv[1][0] == '-') {
        fprintf(stderr, "usage: userdel name\n");
        return 1;
    }
    name = argv[1];
    snprintf(passwd_path, sizeof(passwd_path), "%s/passwd", etc_dir());
    snprintf(group_path, sizeof(group_path), "%s/group", etc_dir());
    if (read_file(passwd_path, database, sizeof(database)) < 0) {
        fprintf(stderr, "userdel: cannot read %s\n", passwd_path);
        return 1;
    }
    {
        const char *cursor = database;
        while (*cursor != '\0') {
            const char *end = strchr(cursor, '\n');
            size_t line_length = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
            if (line_name_is(cursor, name)) {
                found = 1;
                break;
            }
            cursor += line_length;
            if (*cursor == '\n') {
                cursor++;
            }
        }
    }
    if (!found) {
        fprintf(stderr, "userdel: user %s does not exist\n", name);
        return 1;
    }
    if (uid_zero_count(database) <= 1) {
        const char *cursor = database;
        while (*cursor != '\0') {
            const char *end = strchr(cursor, '\n');
            size_t line_length = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
            char line[ACCOUNT_LINE];
            int uid = -1;

            if (line_length >= sizeof(line)) {
                line_length = sizeof(line) - 1;
            }
            memcpy(line, cursor, line_length);
            line[line_length] = '\0';
            if (line_name_is(line, name) && line_field(line, 2, &uid) && uid == 0) {
                fprintf(stderr, "userdel: refusing to remove the last root account\n");
                return 1;
            }
            cursor += line_length;
            if (*cursor == '\n') {
                cursor++;
            }
        }
    }
    length = filter_accounts(database, name, 1, updated, sizeof(updated));
    if (write_file(passwd_path, updated, length) != 0) {
        fprintf(stderr, "userdel: cannot write %s\n", passwd_path);
        return 1;
    }
    if (read_file(group_path, database, sizeof(database)) >= 0) {
        length = filter_accounts(database, name, 0, updated, sizeof(updated));
        (void)write_file(group_path, updated, length);
    }
    (void)reunix_remove_shadow_entry(name);
    printf("Removed %s. The home directory was left in place.\n", name);
    return 0;
}
