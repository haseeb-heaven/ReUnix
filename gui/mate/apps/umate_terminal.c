/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

#define TERM_LINES 32
#define TERM_COLS 74

typedef struct term_state {
    char lines[TERM_LINES][TERM_COLS + 1];
    int line_count;
    char input[TERM_COLS + 1];
    int input_len;
} term_state;

static umate_app term_app;
static term_state *t_data;

static void term_push(const char *s)
{
    int i;

    if (t_data == NULL || s == NULL)
        return;
    if (t_data->line_count < TERM_LINES) {
        (void)snprintf(t_data->lines[t_data->line_count++], TERM_COLS + 1, "%s", s);
    } else {
        for (i = 1; i < TERM_LINES; i++)
            memcpy(t_data->lines[i - 1], t_data->lines[i], TERM_COLS + 1);
        (void)snprintf(t_data->lines[TERM_LINES - 1], TERM_COLS + 1, "%s", s);
    }
}

static void term_print_text(const char *text)
{
    char line[TERM_COLS + 1];
    int n = 0;

    if (text == NULL)
        return;
    while (*text != '\0') {
        if (*text == '\n' || n >= TERM_COLS) {
            line[n] = '\0';
            term_push(line);
            n = 0;
            if (*text == '\n')
                text++;
        } else {
            line[n++] = *text++;
        }
    }
    if (n > 0) {
        line[n] = '\0';
        term_push(line);
    }
}

static void term_exec_external(const char *bin_path, char *const argv[])
{
    int fds[2];
    int pid;

    if (v7_pipe(fds) < 0) {
        term_push("pipe failed");
        return;
    }
    pid = v7_fork();
    if (pid == 0) {
        static char *const envp[2] = { "PATH=/bin:/usr/bin", NULL };
        (void)v7_close(fds[0]);
        (void)v7_close(1);
        (void)v7_dup(fds[1]);
        (void)v7_close(2);
        (void)v7_dup(fds[1]);
        (void)v7_close(fds[1]);
        (void)v7_execve(bin_path, argv, envp);
        v7_exit(127);
    } else if (pid > 0) {
        char buf[512];
        int status = 0;
        int n;

        (void)v7_close(fds[1]);
        while ((n = v7_read(fds[0], buf, sizeof(buf) - 1U)) > 0) {
            buf[n] = '\0';
            term_print_text(buf);
        }
        (void)v7_close(fds[0]);
        (void)v7_wait(&status);
    } else {
        (void)v7_close(fds[0]);
        (void)v7_close(fds[1]);
        term_push("fork failed");
    }
}

static void term_exec_line(const char *raw)
{
    char copy[TERM_COLS + 1];
    char *toks[8];
    int argc = 0;
    char *p;

    (void)snprintf(copy, sizeof(copy), "%s", raw != NULL ? raw : "");
    p = copy;
    while (*p != '\0' && argc < 8) {
        while (*p == ' ' || *p == '\t')
            *p++ = '\0';
        if (*p == '\0')
            break;
        toks[argc++] = p;
        while (*p != '\0' && *p != ' ' && *p != '\t')
            p++;
    }
    toks[argc] = NULL;
    if (argc == 0)
        return;

    if (strcmp(toks[0], "clear") == 0) {
        t_data->line_count = 0;
    } else if (strcmp(toks[0], "pwd") == 0) {
        term_push(umate_fs_cwd());
    } else if (strcmp(toks[0], "cd") == 0) {
        if (!umate_fs_chdir(argc > 1 ? toks[1] : "/home/reunix"))
            term_push("cd: directory not found");
    } else if (strcmp(toks[0], "ls") == 0) {
        umate_dir_entry list[32];
        int cnt = umate_fs_listdir(argc > 1 ? toks[1] : umate_fs_cwd(), list, 32);
        int i;
        for (i = 0; i < cnt; i++) {
            char out[64];
            (void)snprintf(out, sizeof(out), "%s  %-14s %u B",
                           list[i].is_dir ? "d" : "-", list[i].name, list[i].size);
            term_push(out);
        }
    } else if (strcmp(toks[0], "cat") == 0 && argc > 1) {
        char buf[1024];
        int n = umate_fs_readfile(toks[1], buf, (int)sizeof(buf) - 1);
        if (n >= 0) {
            buf[n] = '\0';
            term_print_text(buf);
        } else {
            term_push("cat: cannot open file");
        }
    } else if (strcmp(toks[0], "help") == 0) {
        term_push("Builtins: ls, pwd, cd, cat, clear, help");
        term_push("External: any /bin/* or /usr/bin/* AT&T Unix binary");
    } else {
        char path[96];
        struct v7_stat st;
        (void)snprintf(path, sizeof(path), "/bin/%s", toks[0]);
        if (v7_stat(path, &st) == 0) {
            term_exec_external(path, toks);
        } else {
            (void)snprintf(path, sizeof(path), "/usr/bin/%s", toks[0]);
            if (v7_stat(path, &st) == 0)
                term_exec_external(path, toks);
            else
                term_push("Command not found (try 'help')");
        }
    }
}

static void term_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    int vis = (h - 32) / 16;
    int start;
    int i;
    char prompt[TERM_COLS + 16];

    (void)app;
    if (t_data == NULL)
        return;
    umate_fill_rect(cv, x, y, w, h, UMATE_RGB(14, 18, 22));
    start = t_data->line_count > vis ? (t_data->line_count - vis) : 0;
    for (i = 0; start + i < t_data->line_count; i++) {
        umate_draw_text_limited(cv, x + 8, y + 6 + i * 16,
                                t_data->lines[start + i], (w - 16) / 8,
                                UMATE_RGB(140, 238, 175));
    }
    (void)snprintf(prompt, sizeof(prompt), "$ %s_", t_data->input);
    umate_draw_text_limited(cv, x + 8, y + h - 22, prompt, (w - 16) / 8, th->accent);
}

static void term_key(umate_app *app, uint16_t key, char ascii, uint8_t mods)
{
    char echo[TERM_COLS + 16];

    (void)app;
    (void)mods;
    if (t_data == NULL)
        return;
    if (key == '\n' || key == '\r' || ascii == '\n' || ascii == '\r') {
        (void)snprintf(echo, sizeof(echo), "%s$ %s", umate_fs_cwd(), t_data->input);
        term_push(echo);
        term_exec_line(t_data->input);
        t_data->input[0] = '\0';
        t_data->input_len = 0;
    } else if (ascii == '\b' || key == 0x0eU) {
        if (t_data->input_len > 0)
            t_data->input[--t_data->input_len] = '\0';
    } else if (ascii >= 32 && ascii < 127) {
        if (t_data->input_len < TERM_COLS) {
            t_data->input[t_data->input_len++] = ascii;
            t_data->input[t_data->input_len] = '\0';
        }
    }
}

static void term_open(umate_app *app)
{
    (void)app;
    if (t_data == NULL) {
        t_data = (term_state *)calloc(1, sizeof(*t_data));
        if (t_data == NULL)
            return;
        term_push("ReUnix UTerminal (AT&T / Bell Labs True Unix)");
        term_push("Type 'help', 'uname -a', 'ps', 'ls', or any Unix command.");
    }
}

static void term_close(umate_app *app)
{
    (void)app;
    free(t_data);
    t_data = NULL;
}

void umate_terminal_run(const char *cmd)
{
    umate_app_launch("terminal");
    if (t_data != NULL && cmd != NULL && cmd[0] != '\0') {
        term_push(cmd);
        term_exec_line(cmd);
    }
}

void umate_terminal_register(void)
{
    memset(&term_app, 0, sizeof(term_app));
    term_app.id = "terminal";
    term_app.title = "UTerminal";
    term_app.subtitle = "AT&T Unix shell terminal";
    term_app.cat = UMATE_CAT_SYSTEM;
    term_app.def_w = 620;
    term_app.def_h = 380;
    term_app.open_cb = term_open;
    term_app.draw_cb = term_draw;
    term_app.key_cb = term_key;
    term_app.close_cb = term_close;
    umate_app_register(&term_app);
}
