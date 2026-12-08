/* ReUnix project code; not part of original Research Unix V7. */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

static void
append_field(char *buffer, size_t capacity, bool *first, const char *value)
{
    size_t used = strlen(buffer);
    if (!*first && used + 1U < capacity) {
        buffer[used++] = ' ';
        buffer[used] = '\0';
    }
    snprintf(buffer + used, capacity - used, "%s", value);
    *first = false;
}

int
main(int argc, char **argv, char **envp)
{
    bool show_sysname = false;
    bool show_nodename = false;
    bool show_release = false;
    bool show_version = false;
    bool show_machine = false;
    bool any_flag = false;
    char line[256];
    bool first = true;
    size_t len;

    (void)envp;

    for (int idx = 1; idx < argc; idx++) {
        const char *arg = argv[idx];
        if (arg[0] != '-' || arg[1] == '\0') {
            continue;
        }
        for (int c = 1; arg[c] != '\0'; c++) {
            any_flag = true;
            switch (arg[c]) {
            case 'a':
                show_sysname = true;
                show_nodename = true;
                show_release = true;
                show_version = true;
                show_machine = true;
                break;
            case 's':
                show_sysname = true;
                break;
            case 'n':
                show_nodename = true;
                break;
            case 'r':
                show_release = true;
                break;
            case 'v':
                show_version = true;
                break;
            case 'm':
                show_machine = true;
                break;
            default:
                fprintf(stderr, "usage: uname [-amnrsv]\n");
                return 1;
            }
        }
    }

    if (!any_flag) {
        show_sysname = true;
    }

    line[0] = '\0';
    if (show_sysname) {
        append_field(line, sizeof(line), &first, "ReUnix");
    }
    if (show_nodename) {
        append_field(line, sizeof(line), &first, "ReUnix");
    }
    if (show_release) {
        append_field(line, sizeof(line), &first, "0.0.2");
    }
    if (show_version) {
        append_field(line, sizeof(line), &first, "Research Unix V7");
    }
    if (show_machine) {
        append_field(line, sizeof(line), &first, "i386");
    }

    len = strlen(line);
    if (len + 1U < sizeof(line)) {
        line[len++] = '\n';
        line[len] = '\0';
    }
    v7_write(1, line, len);
    return 0;
}
