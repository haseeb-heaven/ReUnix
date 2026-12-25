/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 useradd(1) for ReUnix's V7 account database. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <v7_auth.h>

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

#define ACCOUNT_FILE_CAPACITY 8192
#define ACCOUNT_LINE 256
#define ACCOUNT_NAME 32

static const char *etc_dir(void)
{
    const char *value = getenv("REUNIX_ETC");
    return (value != NULL && value[0] != '\0') ? value : "/etc";
}

static const char *home_root(void)
{
    const char *value = getenv("REUNIX_HOME");
    return (value != NULL && value[0] != '\0') ? value : "/home";
}

static int valid_name(const char *name)
{
    size_t length = strlen(name);

    if (length == 0 || length >= ACCOUNT_NAME || name[0] == '-' || name[0] == '.') {
        return 0;
    }
    for (size_t i = 0; i < length; i++) {
        char ch = name[i];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.')) {
            return 0;
        }
    }
    return 1;
}

static int read_accounts(const char *path, char *buffer, size_t capacity)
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

static int write_accounts(const char *path, const char *buffer, size_t length)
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

/* Returns 1 on a match and copies the numeric field. field is 0-based. */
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

static int line_name_is(const char *line, const char *name)
{
    size_t length = strlen(name);

    return strncmp(line, name, length) == 0 && line[length] == ':';
}

static int uid_in_use(const char *database, int uid)
{
    const char *cursor = database;

    while (*cursor != '\0') {
        const char *end = strchr(cursor, '\n');
        size_t length = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
        char line[ACCOUNT_LINE];
        int used = -1;

        if (length >= sizeof(line)) {
            length = sizeof(line) - 1;
        }
        memcpy(line, cursor, length);
        line[length] = '\0';
        if (line[0] != '#' && line_field(line, 2, &used) && used == uid) {
            return 1;
        }
        cursor += length;
        if (*cursor == '\n') {
            cursor++;
        }
    }
    return 0;
}

static int next_uid(const char *database)
{
    int uid;

    for (uid = 100; uid < 32000; uid++) {
        if (!uid_in_use(database, uid)) {
            return uid;
        }
    }
    return -1;
}

static int gid_exists(const char *database, int gid)
{
    const char *cursor = database;

    while (*cursor != '\0') {
        const char *end = strchr(cursor, '\n');
        size_t length = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
        char line[ACCOUNT_LINE];
        int value = -1;

        if (length >= sizeof(line)) {
            length = sizeof(line) - 1;
        }
        memcpy(line, cursor, length);
        line[length] = '\0';
        if (line_field(line, 2, &value) && value == gid) {
            return 1;
        }
        cursor += length;
        if (*cursor == '\n') {
            cursor++;
        }
    }
    return 0;
}

static int name_in_use(const char *database, const char *name)
{
    const char *cursor = database;

    while (*cursor != '\0') {
        const char *end = strchr(cursor, '\n');
        size_t length = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
        char line[ACCOUNT_LINE];

        if (length >= sizeof(line)) {
            length = sizeof(line) - 1;
        }
        memcpy(line, cursor, length);
        line[length] = '\0';
        if (line_name_is(line, name)) {
            return 1;
        }
        cursor += length;
        if (*cursor == '\n') {
            cursor++;
        }
    }
    return 0;
}

static void run_mkdir(const char *path)
{
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    int pid = v7_fork();
    int status = 0;

    if (pid == 0) {
        char *args[3];
        args[0] = "mkdir";
        args[1] = (char *)path;
        args[2] = NULL;
        v7_execve("/bin/mkdir", args, environ);
        v7_exit(127);
    }
    if (pid > 0) {
        (void)v7_wait(&status);
    }
#else
    (void)mkdir(path, 0755);
#endif
}

static int make_home(const char *home, int uid, int gid)
{
    run_mkdir(home_root());
    run_mkdir(home);
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    {
        struct v7_stat st;
        if (v7_stat(home, &st) != 0 || (st.st_mode & V7_S_IFMT) != V7_S_IFDIR) {
            return -1;
        }
    }
    /* A non-root useradd cannot chown the home; the account is still usable. */
    (void)v7_chown(home, uid, gid);
    return 0;
#else
    if (access(home, 0) != 0) {
        return -1;
    }
    (void)chown(home, (uid_t)uid, (gid_t)gid);
    return 0;
#endif
}

int main(int argc, char **argv)
{
    char passwd_path[ACCOUNT_LINE];
    char database[ACCOUNT_FILE_CAPACITY];
    char updated[ACCOUNT_FILE_CAPACITY];
    char home[ACCOUNT_LINE];
    char group_path[ACCOUNT_LINE];
    char group_database[ACCOUNT_FILE_CAPACITY];
    const char *name = NULL;
    const char *shell = "/bin/sh";
    int uid = -1;
    int gid = 1;
    int argi = 1;

    home[0] = '\0';
    int length;
    int written;

    while (argi < argc && argv[argi][0] == '-') {
        if (strcmp(argv[argi], "-u") == 0 && argi + 1 < argc) {
            uid = atoi(argv[argi + 1]);
            argi += 2;
        } else if (strcmp(argv[argi], "-g") == 0 && argi + 1 < argc) {
            gid = atoi(argv[argi + 1]);
            argi += 2;
        } else if (strcmp(argv[argi], "-d") == 0 && argi + 1 < argc) {
            snprintf(home, sizeof(home), "%s", argv[argi + 1]);
            argi += 2;
        } else if (strcmp(argv[argi], "-s") == 0 && argi + 1 < argc) {
            shell = argv[argi + 1];
            argi += 2;
        } else {
            fprintf(stderr, "usage: useradd [-u uid] [-g gid] [-d home] [-s shell] name\n");
            return 1;
        }
    }
    if (argi >= argc) {
        fprintf(stderr, "usage: useradd [-u uid] [-g gid] [-d home] [-s shell] name\n");
        return 1;
    }
    name = argv[argi];
    if (!valid_name(name)) {
        fprintf(stderr, "useradd: invalid user name\n");
        return 1;
    }
    snprintf(passwd_path, sizeof(passwd_path), "%s/passwd", etc_dir());
    snprintf(group_path, sizeof(group_path), "%s/group", etc_dir());
    if (read_accounts(group_path, group_database, sizeof(group_database)) >= 0 &&
        !gid_exists(group_database, gid)) {
        fprintf(stderr, "useradd: group %d does not exist\n", gid);
        return 1;
    }
    length = read_accounts(passwd_path, database, sizeof(database));
    if (length < 0) {
        fprintf(stderr, "useradd: cannot read %s\n", passwd_path);
        return 1;
    }
    if (name_in_use(database, name)) {
        fprintf(stderr, "useradd: user %s already exists\n", name);
        return 1;
    }
    if (uid < 0) {
        uid = next_uid(database);
        if (uid < 0) {
            fprintf(stderr, "useradd: no free uid\n");
            return 1;
        }
    } else if (uid_in_use(database, uid)) {
        fprintf(stderr, "useradd: uid %d already in use\n", uid);
        return 1;
    }
    if (home[0] == '\0') {
        snprintf(home, sizeof(home), "%s/%s", home_root(), name);
    }
    written = snprintf(updated, sizeof(updated), "%s%s:x:%d:%d::%s:%s\n",
                       database, name, uid, gid, home, shell);
    if (written < 0 || (size_t)written >= sizeof(updated)) {
        fprintf(stderr, "useradd: account database is full\n");
        return 1;
    }
    if (make_home(home, uid, gid) != 0) {
        fprintf(stderr, "useradd: cannot create %s\n", home);
    }
    if (write_accounts(passwd_path, updated, (size_t)written) != 0) {
        fprintf(stderr, "useradd: cannot write %s\n", passwd_path);
        return 1;
    }
    if (reunix_set_shadow_hash(name, "!locked") != 0) {
        fprintf(stderr, "useradd: cannot update /etc/shadow\n");
        return 1;
    }
    printf("Added %s (uid %d, gid %d, home %s). Set a password with passwd.\n",
           name, uid, gid, home);
    return 0;
}
