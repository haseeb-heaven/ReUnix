/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of id(1), V10-compatible options. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>
#define platform_getuid() v7_getuid()
#define platform_getgid() v7_getgid()
#define platform_geteuid() v7_getuid()
#define platform_getegid() v7_getgid()
#else
#include <unistd.h>
#define platform_getuid() ((int)getuid())
#define platform_getgid() ((int)getgid())
#define platform_geteuid() ((int)geteuid())
#define platform_getegid() ((int)getegid())
#endif

static int lookup_name(const char *path, int id, int field, char *out, size_t capacity)
{
    FILE *fp = fopen(path, "r");
    char line[256];

    if (fp == NULL) {
        return 0;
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
        if (count > field && atoi(fields[field]) == id) {
            snprintf(out, capacity, "%s", fields[0]);
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

static void print_id(const char *prefix, int id, int is_group)
{
    char name[32];

    printf("%s%d", prefix, id);
    if (is_group) {
        if (lookup_name("/etc/group", id, 2, name, sizeof(name))) {
            printf("(%s)", name);
        }
    } else if (lookup_name("/etc/passwd", id, 2, name, sizeof(name))) {
        printf("(%s)", name);
    }
}

int main(int argc, char **argv)
{
    int uid = platform_getuid();
    int gid = platform_getgid();
    int euid = platform_geteuid();
    int egid = platform_getegid();
    int flags = 0;

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-') {
            continue;
        }
        for (int k = 1; argv[i][k] != '\0'; k++) {
            flags++;
            switch (argv[i][k]) {
            case 'u':
                print_id("", euid, 0);
                break;
            case 'g':
                print_id("", egid, 1);
                break;
            case 'U':
                print_id("", uid, 0);
                break;
            case 'G':
                print_id("", gid, 1);
                break;
            case 'l': {
                char name[32];
                if (lookup_name("/etc/passwd", uid, 2, name, sizeof(name))) {
                    printf("%s", name);
                }
                break;
            }
            default:
                fprintf(stderr, "id: unknown option -%c\n", argv[i][k]);
                return 1;
            }
            printf("\n");
        }
    }

    if (flags == 0) {
        print_id("uid=", uid, 0);
        print_id(" gid=", gid, 1);
        if (uid != euid) {
            print_id(" euid=", euid, 0);
        }
        if (gid != egid) {
            print_id(" egid=", egid, 1);
        }
        printf("\n");
    }
    return 0;
}
