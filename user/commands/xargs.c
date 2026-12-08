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

int main(int argc, char **argv)
{
    int max_args = 64;
    bool trace = false;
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
