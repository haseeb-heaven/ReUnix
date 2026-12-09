/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of xargs(1). */

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>
#else
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#define XARGS_MAX_ARGS 128

static int run_command(char *const argv[])
{
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    int pid = v7_fork();
    int status = 0;
    if (pid < 0) {
        return 127;
    }
    if (pid == 0) {
        if (strchr(argv[0], '/') != NULL) {
            v7_execve(argv[0], argv, environ);
        } else {
            char cand[128];
            snprintf(cand, sizeof(cand), "/bin/%s", argv[0]);
            v7_execve(cand, argv, environ);
            snprintf(cand, sizeof(cand), "/usr/bin/%s", argv[0]);
            v7_execve(cand, argv, environ);
        }
        v7_exit(127);
    }
    if (v7_wait(&status) < 0) {
        return 127;
    }
    return (status >> 8) & 0xff;
#else
    pid_t pid = fork();
    int status = 0;
    if (pid < 0) {
        return 127;
    }
    if (pid == 0) {
        execvp(argv[0], argv);
        _exit(127);
    }
    if (waitpid(pid, &status, 0) < 0) {
        return 127;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 127;
#endif
}

static bool read_token(FILE *fp, char *buf, size_t cap)
{
    int ch;
    size_t len = 0;

    while ((ch = fgetc(fp)) != EOF && isspace((unsigned char)ch)) {
    }
    if (ch == EOF) {
        return false;
    }
    while (ch != EOF && !isspace((unsigned char)ch)) {
        if (len + 1U < cap) {
            buf[len++] = (char)ch;
        }
        ch = fgetc(fp);
    }
    buf[len] = '\0';
    return true;
}

static bool replace_all(const char *src, const char *needle, const char *value,
                       char *dst, size_t cap)
{
    size_t needle_len = strlen(needle);
    size_t value_len = strlen(value);
    size_t used = 0;
    bool replaced = false;

    if (needle_len == 0) {
        return false;
    }
    while (*src != '\0') {
        if (strncmp(src, needle, needle_len) == 0) {
            if (used + value_len + 1U > cap) {
                break;
            }
            memcpy(dst + used, value, value_len);
            used += value_len;
            src += needle_len;
            replaced = true;
        } else {
            if (used + 2U > cap) {
                break;
            }
            dst[used++] = *src++;
        }
    }
    dst[used] = '\0';
    return replaced;
}

/* Split one input line into tokens, returning the count. */
static int split_line(char *line, char **tokens, int max_tokens)
{
    int count = 0;
    char *cursor = line;

    while (*cursor != '\0' && count < max_tokens) {
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n') {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }
        tokens[count++] = cursor;
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' && *cursor != '\n') {
            cursor++;
        }
        if (*cursor != '\0') {
            *cursor++ = '\0';
        }
    }
    return count;
}

int main(int argc, char **argv)
{
    int max_args = 64;
    int max_lines = 0;
    bool trace = false;
    bool insert_mode = false;
    char insert_text[32] = "{}";
    int argi = 1;
    int base_argc = 0;
    char *cmd_argv[XARGS_MAX_ARGS];
    static char token_buf[64][256];
    int exit_status = 0;

    while (argi < argc && argv[argi][0] == '-' && argv[argi][1] != '\0') {
        if (strcmp(argv[argi], "--") == 0) {
            argi++;
            break;
        }
        if (strcmp(argv[argi], "-t") == 0) {
            trace = true;
            argi++;
        } else if (strcmp(argv[argi], "-n") == 0) {
            if (argi + 1 >= argc) {
                fprintf(stderr, "xargs: missing count\n");
                return 1;
            }
            max_args = atoi(argv[++argi]);
            argi++;
        } else if (strncmp(argv[argi], "-n", 2) == 0 && argv[argi][2] != '\0') {
            max_args = atoi(argv[argi] + 2);
            argi++;
        } else if (strcmp(argv[argi], "-l") == 0) {
            max_lines = 1;
            argi++;
            if (argi < argc && argv[argi][0] >= '0' && argv[argi][0] <= '9') {
                max_lines = atoi(argv[argi++]);
            }
        } else if (strncmp(argv[argi], "-l", 2) == 0 && argv[argi][2] != '\0') {
            max_lines = atoi(argv[argi] + 2);
            argi++;
        } else if (strncmp(argv[argi], "-i", 2) == 0) {
            insert_mode = true;
            if (argv[argi][2] != '\0') {
                snprintf(insert_text, sizeof(insert_text), "%s", argv[argi] + 2);
            }
            argi++;
        } else {
            fprintf(stderr, "xargs: invalid option %s\n", argv[argi]);
            return 1;
        }
    }

    if (max_args <= 0 || max_args > 64) {
        max_args = 64;
    }

    if (argi >= argc) {
        cmd_argv[base_argc++] = "echo";
    } else {
        for (int i = argi; i < argc && base_argc < 32; i++) {
            cmd_argv[base_argc++] = argv[i];
        }
    }

    if (insert_mode) {
        char line[256];
        while (fgets(line, (int)sizeof(line), stdin) != NULL) {
            char *cmd_line_argv[XARGS_MAX_ARGS];
            static char args_buf[XARGS_MAX_ARGS][256];
            int cmd_count = 0;
            bool substituted = false;
            size_t len = strlen(line);

            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
                line[--len] = '\0';
            }
            for (int i = 0; i < base_argc && cmd_count < XARGS_MAX_ARGS - 2; i++) {
                if (replace_all(cmd_argv[i], insert_text, line,
                                args_buf[cmd_count], sizeof(args_buf[cmd_count]))) {
                    substituted = true;
                }
                cmd_line_argv[cmd_count] = args_buf[cmd_count];
                cmd_count++;
            }
            if (!substituted && cmd_count < XARGS_MAX_ARGS - 1) {
                cmd_line_argv[cmd_count++] = line;
            }
            cmd_line_argv[cmd_count] = NULL;
            if (trace) {
                for (int i = 0; i < cmd_count; i++) {
                    fprintf(stderr, "%s%s", i > 0 ? " " : "", cmd_line_argv[i]);
                }
                fprintf(stderr, "\n");
            }
            if (run_command(cmd_line_argv) != 0) {
                exit_status = 123;
            }
        }
        return exit_status;
    }

    if (max_lines > 0) {
        char line[512];
        while (fgets(line, (int)sizeof(line), stdin) != NULL) {
            char *line_argv[XARGS_MAX_ARGS];
            int total = 0;
            for (int l = 0; l < max_lines && total < XARGS_MAX_ARGS - 2; l++) {
                int added = split_line(line, line_argv + total, XARGS_MAX_ARGS - 2 - total);
                for (int k = 0; k < added; k++) {
                    snprintf(token_buf[total + k], sizeof(token_buf[0]), "%s",
                             line_argv[total + k]);
                    line_argv[total + k] = token_buf[total + k];
                }
                total += added;
                if (l + 1 < max_lines && fgets(line, (int)sizeof(line), stdin) == NULL) {
                    break;
                }
            }
            if (total == 0) {
                continue;
            }
            for (int i = 0; i < total; i++) {
                cmd_argv[base_argc + i] = line_argv[i];
            }
            cmd_argv[base_argc + total] = NULL;
            if (trace) {
                for (int i = 0; i < base_argc + total; i++) {
                    fprintf(stderr, "%s%s", i > 0 ? " " : "", cmd_argv[i]);
                }
                fprintf(stderr, "\n");
            }
            if (run_command(cmd_argv) != 0) {
                exit_status = 123;
            }
        }
        return exit_status;
    }

    for (;;) {
        int count = 0;
        while (count < max_args && read_token(stdin, token_buf[count], sizeof(token_buf[count]))) {
            cmd_argv[base_argc + count] = token_buf[count];
            count++;
        }
        if (count == 0) {
            break;
        }
        cmd_argv[base_argc + count] = NULL;
        if (trace) {
            for (int i = 0; i < base_argc + count; i++) {
                fprintf(stderr, "%s%s", i > 0 ? " " : "", cmd_argv[i]);
            }
            fprintf(stderr, "\n");
        }
        {
            int rc = run_command(cmd_argv);
            if (rc != 0) {
                exit_status = 123;
            }
        }
    }
    return exit_status;
}
