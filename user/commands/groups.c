/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of groups(1), V10-compatible output. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>
#define platform_getuid() v7_getuid()
#define platform_getgid() v7_getgid()
#define platform_geteuid() v7_geteuid()
#define platform_getegid() v7_getegid()
#else
#include <unistd.h>
#define platform_getuid() ((int)getuid())
#define platform_getgid() ((int)getgid())
#define platform_geteuid() ((int)geteuid())
#define platform_getegid() ((int)getegid())
#endif

static int group_name(int gid, char *out, size_t capacity)
{
    FILE *fp = fopen("/etc/group", "r");
    char line[256];

    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        char *fields[5];
        int count = 0;
        char *cursor = line;

        fields[count++] = cursor;
        while (*cursor != '\0' && count < 5) {
            if (*cursor == ':' || *cursor == '\n') {
                if (*cursor == '\n') {
                    *cursor = '\0';
                } else {
                    *cursor = '\0';
                    fields[count++] = cursor + 1;
                }
            }
            cursor++;
        }
        if (count > 2 && atoi(fields[2]) == gid) {
            snprintf(out, capacity, "%s", fields[0]);
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

static int member_of(const char *members, const char *user)
{
    size_t user_len = strlen(user);
    const char *cursor = members;

    while (*cursor != '\0') {
        const char *end = strchr(cursor, ',');
        size_t len = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
        if (len == user_len && strncmp(cursor, user, len) == 0) {
            return 1;
        }
        if (end == NULL) {
            break;
        }
        cursor = end + 1;
    }
    return 0;
}

static void print_groups(const char *user, int gid)
{
    FILE *fp;
    char line[256];
    char name[32];
    int first = 1;

    if (group_name(gid, name, sizeof(name))) {
        printf("%s", name);
        first = 0;
    }
    fp = fopen("/etc/group", "r");
    if (fp == NULL) {
        printf("\n");
        return;
    }
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        char *fields[5];
        int count = 0;
        char *cursor = line;

        fields[count++] = cursor;
        while (*cursor != '\0' && count < 5) {
            if (*cursor == ':' || *cursor == '\n') {
                if (*cursor == '\n') {
                    *cursor = '\0';
                } else {
                    *cursor = '\0';
                    fields[count++] = cursor + 1;
                }
            }
            cursor++;
        }
        if (count > 3 && atoi(fields[2]) != gid && member_of(fields[3], user)) {
            printf("%s%s", first ? "" : " ", fields[0]);
            first = 0;
        }
    }
    fclose(fp);
    printf("\n");
}

static void user_gid(const char *wanted, int *uid, int *gid, char *name, size_t capacity)
{
    FILE *fp = fopen("/etc/passwd", "r");
    char line[256];

    *uid = platform_getuid();
    *gid = platform_getgid();
    if (!group_name(*gid, name, capacity)) {
        snprintf(name, capacity, "user%d", *gid);
    }
    if (fp == NULL) {
        return;
    }
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        char *fields[8];
        int count = 0;
        char *cursor = line;

        fields[count++] = cursor;
        while (*cursor != '\0' && count < 8) {
            if (*cursor == ':' || *cursor == '\n') {
                if (*cursor == '\n') {
                    *cursor = '\0';
                } else {
                    *cursor = '\0';
                    fields[count++] = cursor + 1;
                }
            }
            cursor++;
        }
        if (count < 4) {
            continue;
        }
        if ((wanted == NULL && atoi(fields[2]) == *uid) ||
            (wanted != NULL && strcmp(fields[0], wanted) == 0)) {
            *uid = atoi(fields[2]);
            *gid = atoi(fields[3]);
            snprintf(name, capacity, "%s", fields[0]);
            break;
        }
    }
    fclose(fp);
}

int main(int argc, char **argv)
{
    if (argc <= 1) {
        int uid;
        int gid;
        char name[32];
        user_gid(NULL, &uid, &gid, name, sizeof(name));
        print_groups(name, gid);
        return 0;
    }
    for (int i = 1; i < argc; i++) {
        int uid;
        int gid;
        char name[32];
        user_gid(argv[i], &uid, &gid, name, sizeof(name));
        print_groups(name, gid);
    }
    return 0;
}
