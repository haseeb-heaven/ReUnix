/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of a small mk(1) build tool. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif

#define MK_MAX_TARGETS 64
#define MK_MAX_PREREQS 16
#define MK_MAX_RECIPES 32
#define MK_LINE 256
#define MK_MAX_VARS 96
#define MK_DEPTH 24

struct mk_var {
    char name[32];
    char value[MK_LINE];
};

struct mk_target {
    char name[64];
    char prereq[MK_MAX_PREREQS][64];
    int prereq_count;
    char recipe[MK_MAX_RECIPES][MK_LINE];
    int recipe_count;
    int visiting;
    int built;
};

static struct mk_target mk_targets[MK_MAX_TARGETS];
static int mk_target_count;
static struct mk_var mk_vars[MK_MAX_VARS];
static int mk_var_count;
static int mk_dry_run;
static int mk_keep_going;
static int mk_failed;

static void copy_bounded(char *dst, size_t cap, const char *src)
{
    size_t len = strlen(src);
    if (len >= cap) {
        len = cap - 1U;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

static void trim(char *text)
{
    size_t len = strlen(text);
    while (len > 0 && (text[len - 1] == '\n' || text[len - 1] == '\r')) {
        text[--len] = '\0';
    }
}

static struct mk_target *find_target(const char *name)
{
    for (int i = 0; i < mk_target_count; i++) {
        if (strcmp(mk_targets[i].name, name) == 0) {
            return &mk_targets[i];
        }
    }
    return NULL;
}

static struct mk_target *new_target(const char *name)
{
    struct mk_target *target;

    if (mk_target_count >= MK_MAX_TARGETS) {
        return NULL;
    }
    target = &mk_targets[mk_target_count++];
    memset(target, 0, sizeof(*target));
    snprintf(target->name, sizeof(target->name), "%s", name);
    return target;
}

static const char *lookup_var(const char *name, size_t len)
{
    for (int i = mk_var_count - 1; i >= 0; i--) {
        if (strlen(mk_vars[i].name) == len && strncmp(mk_vars[i].name, name, len) == 0) {
            return mk_vars[i].value;
        }
    }
    return NULL;
}

static void expand(const char *input, char *output, size_t capacity)
{
    size_t out = 0;

    while (*input != '\0' && out + 1 < capacity) {
        if (*input != '$') {
            output[out++] = *input++;
            continue;
        }
        input++;
        if (*input == '{') {
            const char *end = strchr(input, '}');
            if (end != NULL) {
                const char *value = lookup_var(input + 1, (size_t)(end - input - 1));
                if (value != NULL) {
                    while (*value != '\0' && out + 1 < capacity) {
                        output[out++] = *value++;
                    }
                }
                input = end + 1;
                continue;
            }
        }
        {
            size_t len = 0;
            const char *value;
            while (input[len] != '\0' &&
                   ((input[len] >= 'A' && input[len] <= 'Z') ||
                    (input[len] >= 'a' && input[len] <= 'z') ||
                    (input[len] >= '0' && input[len] <= '9') || input[len] == '_')) {
                len++;
            }
            if (len == 0) {
                output[out++] = '$';
                continue;
            }
            value = lookup_var(input, len);
            if (value != NULL) {
                while (*value != '\0' && out + 1 < capacity) {
                    output[out++] = *value++;
                }
            }
            input += len;
        }
    }
    output[out] = '\0';
}

static int file_mtime(const char *path, long *mtime)
{
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    struct v7_stat st;
    if (v7_stat(path, &st) != 0) {
        return -1;
    }
    *mtime = (long)st.st_mtime;
    return 0;
#else
    struct stat st;
    if (stat(path, &st) != 0) {
        return -1;
    }
    *mtime = (long)st.st_mtime;
    return 0;
#endif
}

static int run_shell(const char *command)
{
    char *argv[4];

    argv[0] = "sh";
    argv[1] = "-c";
    argv[2] = (char *)command;
    argv[3] = NULL;
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    {
        int pid = v7_fork();
        int status = 0;

        if (pid < 0) {
            return 127;
        }
        if (pid == 0) {
            v7_execve("/bin/sh", argv, environ);
            v7_exit(127);
        }
        if (v7_wait(&status) < 0) {
            return 127;
        }
        return (status >> 8) & 0xff;
    }
#else
    {
        pid_t pid = fork();
        int status = 0;

        if (pid < 0) {
            return 127;
        }
        if (pid == 0) {
            execvp("sh", argv);
            _exit(127);
        }
        if (waitpid(pid, &status, 0) < 0) {
            return 127;
        }
        return WIFEXITED(status) ? WEXITSTATUS(status) : 127;
    }
#endif
}

static void set_var(const char *name, const char *value)
{
    for (int i = mk_var_count - 1; i >= 0; i--) {
        if (strcmp(mk_vars[i].name, name) == 0) {
            snprintf(mk_vars[i].value, sizeof(mk_vars[0].value), "%s", value);
            return;
        }
    }
    if (mk_var_count < MK_MAX_VARS) {
        snprintf(mk_vars[mk_var_count].name, sizeof(mk_vars[0].name), "%s", name);
        snprintf(mk_vars[mk_var_count].value, sizeof(mk_vars[0].value), "%s", value);
        mk_var_count++;
    }
}

static int build(const char *name, int depth)
{
    struct mk_target *target = find_target(name);
    long target_time = 0;
    int have_target;
    int needed;

    if (depth > MK_DEPTH) {
        fprintf(stderr, "mk: dependency loop at %s\n", name);
        return 1;
    }
    if (target == NULL) {
        return file_mtime(name, &target_time) == 0 ? 0 : 1;
    }
    if (target->built) {
        return 0;
    }
    if (target->visiting) {
        fprintf(stderr, "mk: dependency loop at %s\n", name);
        return 1;
    }
    target->visiting = 1;
    have_target = file_mtime(name, &target_time) == 0;
    needed = !have_target;
    for (int i = 0; i < target->prereq_count; i++) {
        long prereq_time = 0;

        if (build(target->prereq[i], depth + 1) != 0) {
            target->visiting = 0;
            return 1;
        }
        if (file_mtime(target->prereq[i], &prereq_time) == 0) {
            if (!have_target || prereq_time > target_time) {
                needed = 1;
            }
        }
    }
    if (target->recipe_count == 0) {
        target->visiting = 0;
        target->built = 1;
        return 0;
    }
    if (needed) {
        for (int i = 0; i < target->recipe_count; i++) {
            char command[MK_LINE];
            const char *recipe = target->recipe[i];
            int ignore_error = 0;

            while (*recipe == '@' || *recipe == '-' || *recipe == '+') {
                if (*recipe == '-') {
                    ignore_error = 1;
                }
                recipe++;
            }
            set_var("target", name);
            set_var("prereq", target->prereq_count > 0 ? target->prereq[0] : "");
            expand(recipe, command, sizeof(command));
            if (command[0] == '\0') {
                continue;
            }
            if (mk_dry_run) {
                printf("%s\n", command);
            } else if (run_shell(command) != 0 && !ignore_error) {
                fprintf(stderr, "mk: recipe failed for %s: %s\n", name, command);
                target->visiting = 0;
                if (mk_keep_going) {
                    return 0;
                }
                return 1;
            }
        }
    }
    target->visiting = 0;
    target->built = 1;
    return 0;
}

static int parse_line(char *line, struct mk_target **current)
{
    char *colon;
    char *equals;
    char expanded[MK_LINE];

    trim(line);
    if (line[0] == '\0' || line[0] == '#') {
        return 0;
    }
    if ((line[0] == '\t' || line[0] == ' ') && *current != NULL) {
        if ((*current)->recipe_count < MK_MAX_RECIPES) {
            snprintf((*current)->recipe[(*current)->recipe_count++], MK_LINE, "%s",
                     line + 1);
        }
        return 0;
    }
    colon = strchr(line, ':');
    equals = strchr(line, '=');
    if (equals != NULL && (colon == NULL || equals < colon)) {
        char *name = line;
        char *value = equals + 1;
        char *space;

        *equals = '\0';
        space = strchr(name, ' ');
        if (space != NULL) {
            *space = '\0';
        }
        while (*value == ' ' || *value == '\t') {
            value++;
        }
        if (mk_var_count < MK_MAX_VARS) {
            snprintf(mk_vars[mk_var_count].name, sizeof(mk_vars[0].name), "%s", name);
            snprintf(mk_vars[mk_var_count].value, sizeof(mk_vars[0].value), "%s", value);
            mk_var_count++;
        }
        return 0;
    }
    if (colon == NULL) {
        return 0;
    }
    *colon = '\0';
    {
        char target_name[64];
        char *prereq = colon + 1;
        struct mk_target *target;

        expand(line, expanded, sizeof(expanded));
        copy_bounded(target_name, sizeof(target_name), expanded);
        target = find_target(target_name);
        if (target == NULL) {
            target = new_target(target_name);
        }
        *current = target;
        while (*prereq != '\0' && target != NULL) {
            char *start = prereq;
            while (*start == ' ' || *start == '\t') {
                start++;
            }
            if (*start == '\0') {
                break;
            }
            prereq = start;
            while (*prereq != '\0' && *prereq != ' ' && *prereq != '\t') {
                prereq++;
            }
            if (*prereq != '\0') {
                *prereq++ = '\0';
            }
            expand(start, expanded, sizeof(expanded));
            if (expanded[0] != '\0' && target->prereq_count < MK_MAX_PREREQS) {
                copy_bounded(target->prereq[target->prereq_count++], sizeof(target->prereq[0]),
                             expanded);
            }
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *mkfile = "mkfile";
    char line[MK_LINE];
    struct mk_target *current = NULL;
    FILE *fp;
    int argi = 1;
    int status = 0;

    while (argi < argc && argv[argi][0] == '-') {
        if (strcmp(argv[argi], "-n") == 0) {
            mk_dry_run = 1;
            argi++;
        } else if (strcmp(argv[argi], "-k") == 0) {
            mk_keep_going = 1;
            argi++;
        } else if (strcmp(argv[argi], "-f") == 0 && argi + 1 < argc) {
            mkfile = argv[argi + 1];
            argi += 2;
        } else {
            fprintf(stderr, "usage: mk [-n] [-f mkfile] [target ...]\n");
            return 1;
        }
    }
    for (int i = 0; environ != NULL && environ[i] != NULL; i++) {
        const char *entry = environ[i];
        const char *equals = strchr(entry, '=');
        if (equals != NULL && (size_t)(equals - entry) < 32) {
            char name[32];
            size_t length = (size_t)(equals - entry);
            memcpy(name, entry, length);
            name[length] = '\0';
            set_var(name, equals + 1);
        }
    }
    fp = fopen(mkfile, "r");
    if (fp == NULL) {
        fprintf(stderr, "mk: cannot open %s\n", mkfile);
        return 1;
    }
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        (void)parse_line(line, &current);
    }
    fclose(fp);

    if (argi >= argc) {
        if (mk_target_count == 0) {
            fprintf(stderr, "mk: no targets in %s\n", mkfile);
            return 1;
        }
        status = build(mk_targets[0].name, 0);
    } else {
        for (; argi < argc && status == 0; argi++) {
            status = build(argv[argi], 0);
        }
    }
    return (mk_failed || status != 0) ? 1 : 0;
}
