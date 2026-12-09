/* ReUnix project code; not part of original Research Unix V7.
 *
 * UTerminal: UDE graphical terminal.  The interpreter is built in:
 * commands run through the V7 system calls and pure-C helpers in this
 * process, so no userland binary is exec'd.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <v7_sys.h>

#include "mw/mw_calutil.h"
#include "mw/mw_fs.h"
#include "mw/mw_shellutil.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"
#include "mw/mw_v7host.h"

#define TERM_COLS 74
#define TERM_ROWS 19
#define TERM_SCROLLBACK_MAX 48
#define TERM_WIDTH 620
#define TERM_HEIGHT 380
#define TERM_HEADER_H 26
#define TERM_LINE_HEIGHT 17
#define TERM_HISTORY_MAX 16

typedef struct terminal_state {
    mw_app *app;
    char lines[TERM_SCROLLBACK_MAX][TERM_COLS + 1];
    int line_count;
    int scroll_offset;
    char input[TERM_COLS + 1];
    int input_length;
    char history[TERM_HISTORY_MAX][TERM_COLS + 1];
    int history_count;
    int history_pos;
} terminal_state;

static mw_app terminal_app;
static terminal_state terminal;

static void terminal_push_line(terminal_state *state, const char *text)
{
    int length = (int)strlen(text);

    if (length > TERM_COLS)
        length = TERM_COLS;
    if (state->line_count == TERM_SCROLLBACK_MAX) {
        memmove(state->lines[0], state->lines[1],
                (size_t)(TERM_SCROLLBACK_MAX - 1) * sizeof(state->lines[0]));
        state->line_count--;
    }
    memcpy(state->lines[state->line_count], text, (size_t)length);
    state->lines[state->line_count][length] = '\0';
    state->line_count++;
    state->scroll_offset = 0;
}

static void terminal_print(terminal_state *state, const char *text)
{
    char line[TERM_COLS + 1];
    int used = 0;

    while (*text != '\0') {
        if (*text == '\n' || used == TERM_COLS) {
            line[used] = '\0';
            terminal_push_line(state, line);
            used = 0;
            if (*text == '\n')
                text++;
            continue;
        }
        line[used++] = *text++;
    }
    if (used > 0) {
        line[used] = '\0';
        terminal_push_line(state, line);
    }
}

static void terminal_draw(terminal_state *state)
{
    GR_WINDOW_ID wid = state->app->wid;
    char prompt[TERM_COLS + 1];
    int index;
    int px;
    int py;

    const mw_theme_palette *th = mw_theme_current();

    int max_scroll = state->line_count > TERM_ROWS ? state->line_count - TERM_ROWS : 0;
    int start;
    int shown;

    if (state->scroll_offset < 0)
        state->scroll_offset = 0;
    if (state->scroll_offset > max_scroll)
        state->scroll_offset = max_scroll;
    start = (state->line_count > TERM_ROWS)
                ? (state->line_count - TERM_ROWS - state->scroll_offset)
                : 0;
    shown = state->line_count - start;
    if (shown > TERM_ROWS)
        shown = TERM_ROWS;

    mw_fill_rect(wid, mw_gc, 0, 0, TERM_WIDTH, TERM_HEIGHT, MW_COLOR_TERM_BG);
    mw_fill_rect(wid, mw_gc, 0, 0, TERM_WIDTH, TERM_HEADER_H, th->panel);
    mw_fill_rect(wid, mw_gc, 0, TERM_HEADER_H - 1, TERM_WIDTH, 1, th->accent);
    mw_draw_text(wid, mw_gc, 10, 5, "UTerminal  (in-process V7 built-ins, type 'help')",
                 th->panel_text);
    if (state->scroll_offset > 0) {
        char sbuf[24];
        (void)snprintf(sbuf, sizeof(sbuf), "[-%d lines]", state->scroll_offset);
        mw_draw_text_right(wid, mw_gc, TERM_WIDTH - 10, 5, sbuf, th->accent);
    }

    for (index = 0; index < shown; index++) {
        mw_draw_text_limited(wid, mw_gc, 10,
                             TERM_HEADER_H + 6 + index * TERM_LINE_HEIGHT,
                             state->lines[start + index], TERM_COLS, MW_COLOR_TERM_FG);
    }

    (void)snprintf(prompt, sizeof(prompt), "%s$ ", mw_fs_cwd());
    py = TERM_HEADER_H + 6 + TERM_ROWS * TERM_LINE_HEIGHT;
    mw_draw_text_limited(wid, mw_gc, 10, py, prompt, TERM_COLS, MW_COLOR_ACCENT);
    px = 10 + mw_text_width(prompt);
    mw_draw_text_limited(wid, mw_gc, px, py, state->input, TERM_COLS, MW_COLOR_TERM_FG);
    mw_fill_rect(wid, mw_gc, px + mw_text_width(state->input) + 1, py + 2, 7, 13,
                 MW_COLOR_ACCENT);
    GrFlush();
}

static void command_help(terminal_state *state)
{
    terminal_print(state, "Built-ins: ls cd pwd cat head wc grep echo date cal\n");
    terminal_print(state, "           rm touch mkdir uname id free clear help\n");
}

static void command_ls(terminal_state *state, int argc, char **argv)
{
    mw_dir_entry entries[MW_FS_MAX_ENTRIES];
    char line[TERM_COLS + 1];
    const char *path = argc > 1 ? argv[1] : ".";
    int used = 0;
    int count;
    int i;

    count = mw_fs_listdir(path, entries, MW_FS_MAX_ENTRIES);
    if (count < 0) {
        terminal_print(state, "ls: cannot open directory\n");
        return;
    }
    line[0] = '\0';
    for (i = 0; i < count; i++) {
        char item[MW_FS_MAX_NAME + 4];
        int len;

        (void)snprintf(item, sizeof(item), "%s%s  ", entries[i].name,
                       entries[i].is_dir ? "/" : "");
        len = (int)strlen(item);
        if (used + len > TERM_COLS) {
            terminal_push_line(state, line);
            used = 0;
            line[0] = '\0';
        }
        memcpy(line + used, item, (size_t)len);
        used += len;
        line[used] = '\0';
    }
    if (used > 0)
        terminal_push_line(state, line);
}

static void command_cat_or_head(terminal_state *state, int argc, char **argv, int max_lines)
{
    char resolved[MW_PATH_MAX];
    char content[MW_FS_MAX_FILE + 1];
    int len;
    int i = 0;
    int lines = 0;

    if (argc < 2) {
        terminal_print(state, "missing file argument\n");
        return;
    }
    mw_fs_resolve(resolved, (int)sizeof(resolved), argv[1]);
    len = mw_fs_readfile(resolved, content, sizeof(content));
    if (len < 0) {
        terminal_print(state, "cannot read file\n");
        return;
    }
    if (max_lines > 0) {
        while (i < len && lines < max_lines) {
            if (content[i] == '\n')
                lines++;
            i++;
        }
        content[i] = '\0';
    }
    terminal_print(state, content);
    if (len > 0 && content[strlen(content) - 1] != '\n')
        terminal_print(state, "\n");
}

static void command_wc(terminal_state *state, int argc, char **argv)
{
    char resolved[MW_PATH_MAX];
    char content[MW_FS_MAX_FILE + 1];
    char out[64];
    int len;
    int lines = 0;
    int words = 0;
    bool in_word = false;
    int i;

    if (argc < 2) {
        terminal_print(state, "wc: missing file\n");
        return;
    }
    mw_fs_resolve(resolved, (int)sizeof(resolved), argv[1]);
    len = mw_fs_readfile(resolved, content, sizeof(content));
    if (len < 0) {
        terminal_print(state, "wc: cannot read file\n");
        return;
    }
    for (i = 0; i < len; i++) {
        if (content[i] == '\n')
            lines++;
        if (content[i] == ' ' || content[i] == '\t' || content[i] == '\n' ||
            content[i] == '\r') {
            in_word = false;
        } else if (!in_word) {
            in_word = true;
            words++;
        }
    }
    (void)snprintf(out, sizeof(out), " %d lines  %d words  %d bytes  %s\n",
                   lines, words, len, argv[1]);
    terminal_print(state, out);
}

static void command_grep(terminal_state *state, int argc, char **argv)
{
    char resolved[MW_PATH_MAX];
    char content[MW_FS_MAX_FILE + 1];
    int len;
    int i = 0;

    if (argc < 3) {
        terminal_print(state, "usage: grep <pattern> <file>\n");
        return;
    }
    mw_fs_resolve(resolved, (int)sizeof(resolved), argv[2]);
    len = mw_fs_readfile(resolved, content, sizeof(content));
    if (len < 0) {
        terminal_print(state, "grep: cannot read file\n");
        return;
    }
    while (i < len) {
        int start = i;
        while (i < len && content[i] != '\n')
            i++;
        content[i] = '\0';
        if (strstr(content + start, argv[1]) != NULL) {
            terminal_print(state, content + start);
            terminal_print(state, "\n");
        }
        i++;
    }
}

static void command_free(terminal_state *state)
{
    struct reunix_mem_info minfo;
    char buf[72];

    if (!mw_v7host_get_mem_info(&minfo)) {
        terminal_print(state, "free: memory info unavailable\n");
        return;
    }
    (void)snprintf(buf, sizeof(buf), "total: %u KiB   used: %u KiB   free: %u KiB\n",
                   minfo.usable_pages * (minfo.page_size / 1024U),
                   minfo.used_pages * (minfo.page_size / 1024U),
                   minfo.free_pages * (minfo.page_size / 1024U));
    terminal_print(state, buf);
}

static void command_cal(terminal_state *state)
{
    time_t now = (time_t)mw_local_time(NULL);
    struct tm *parts = localtime(&now);
    int year = parts ? parts->tm_year + 1900 : 2026;
    int month = parts ? parts->tm_mon + 1 : 12;
    int wd = mw_cal_weekday(year, month, 1);
    int days = mw_cal_days_in_month(year, month);
    char line[48];
    int used = 0;
    int d;

    (void)snprintf(line, sizeof(line), "   %s %d\n", mw_cal_month_name(month), year);
    terminal_print(state, line);
    terminal_print(state, "Su Mo Tu We Th Fr Sa\n");
    used = 0;
    for (d = 0; d < wd; d++) {
        memcpy(line + used, "   ", 3);
        used += 3;
    }
    for (d = 1; d <= days; d++) {
        (void)snprintf(line + used, sizeof(line) - (size_t)used, "%2d ", d);
        used += 3;
        if ((wd + d) % 7 == 0 || d == days) {
            line[used] = '\0';
            terminal_push_line(state, line);
            used = 0;
        }
    }
}

static void command_date(terminal_state *state)
{
    time_t now = (time_t)mw_local_time(NULL);
    struct tm *parts = localtime(&now);
    char buf[48];

    if (parts == NULL) {
        terminal_print(state, "date: unavailable\n");
        return;
    }
    (void)snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d\n",
                   parts->tm_year + 1900, parts->tm_mon + 1, parts->tm_mday,
                   parts->tm_hour, parts->tm_min, parts->tm_sec);
    terminal_print(state, buf);
}

static void terminal_execute(terminal_state *state, char *line)
{
    char copy[TERM_COLS + 1];
    char *argv[8];
    int argc;

    strncpy(copy, line, sizeof(copy) - 1);
    copy[sizeof(copy) - 1] = '\0';
    argc = mw_parse_args(copy, argv, 8);
    if (argc <= 0)
        return;

    if (strcmp(argv[0], "help") == 0) {
        command_help(state);
    } else if (strcmp(argv[0], "ls") == 0) {
        command_ls(state, argc, argv);
    } else if (strcmp(argv[0], "cd") == 0) {
        const char *target = argc > 1 ? argv[1] : "/";
        if (mw_fs_chdir(target) < 0)
            terminal_print(state, "cd: no such directory\n");
    } else if (strcmp(argv[0], "pwd") == 0) {
        terminal_print(state, mw_fs_cwd());
        terminal_print(state, "\n");
    } else if (strcmp(argv[0], "cat") == 0) {
        command_cat_or_head(state, argc, argv, 0);
    } else if (strcmp(argv[0], "head") == 0) {
        command_cat_or_head(state, argc, argv, 10);
    } else if (strcmp(argv[0], "wc") == 0) {
        command_wc(state, argc, argv);
    } else if (strcmp(argv[0], "grep") == 0) {
        command_grep(state, argc, argv);
    } else if (strcmp(argv[0], "echo") == 0) {
        int i;
        for (i = 1; i < argc; i++) {
            if (i > 1)
                terminal_print(state, " ");
            terminal_print(state, argv[i]);
        }
        terminal_print(state, "\n");
    } else if (strcmp(argv[0], "date") == 0) {
        command_date(state);
    } else if (strcmp(argv[0], "cal") == 0) {
        command_cal(state);
    } else if (strcmp(argv[0], "free") == 0) {
        command_free(state);
    } else if (strcmp(argv[0], "uname") == 0) {
        terminal_print(state, "ReUnix 0.0.4 Research-Unix-V7 i386 IA-32\n");
    } else if (strcmp(argv[0], "id") == 0) {
        char idbuf[48];
        (void)snprintf(idbuf, sizeof(idbuf), "uid=%d gid=%d pid=%d\n",
                       v7_getuid(), v7_getgid(), v7_getpid());
        terminal_print(state, idbuf);
    } else if (strcmp(argv[0], "mkdir") == 0) {
        char resolved[MW_PATH_MAX];
        if (argc < 2)
            terminal_print(state, "mkdir: missing dir\n");
        else {
            mw_fs_resolve(resolved, (int)sizeof(resolved), argv[1]);
            if (mw_fs_mkdir(resolved) < 0)
                terminal_print(state, "mkdir: failed\n");
        }
    } else if (strcmp(argv[0], "rm") == 0) {
        char resolved[MW_PATH_MAX];
        if (argc < 2)
            terminal_print(state, "rm: missing file\n");
        else {
            mw_fs_resolve(resolved, (int)sizeof(resolved), argv[1]);
            if (v7_unlink(resolved) < 0)
                terminal_print(state, "rm: cannot remove\n");
        }
    } else if (strcmp(argv[0], "touch") == 0) {
        char resolved[MW_PATH_MAX];
        int fd;
        if (argc < 2)
            terminal_print(state, "touch: missing file\n");
        else {
            mw_fs_resolve(resolved, (int)sizeof(resolved), argv[1]);
            fd = v7_creat(resolved, 0644);
            if (fd < 0)
                terminal_print(state, "touch: cannot create\n");
            else
                (void)v7_close(fd);
        }
    } else if (strcmp(argv[0], "clear") == 0) {
        state->line_count = 0;
    } else {
        terminal_print(state, "not a built-in: ");
        terminal_print(state, argv[0]);
        terminal_print(state, "\n");
    }
}

static void terminal_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        terminal_draw(&terminal);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        GrSetFocus(app->wid);
        if ((event->button.changebuttons & GR_BUTTON_SCROLLUP) != 0) {
            terminal.scroll_offset += 3;
            terminal_draw(&terminal);
        } else if ((event->button.changebuttons & GR_BUTTON_SCROLLDN) != 0) {
            terminal.scroll_offset -= 3;
            if (terminal.scroll_offset < 0)
                terminal.scroll_offset = 0;
            terminal_draw(&terminal);
        }
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY key = event->keystroke.ch;

        if (key == MWKEY_PAGEUP) {
            terminal.scroll_offset += 8;
            terminal_draw(&terminal);
            return;
        } else if (key == MWKEY_PAGEDOWN) {
            terminal.scroll_offset -= 8;
            if (terminal.scroll_offset < 0)
                terminal.scroll_offset = 0;
            terminal_draw(&terminal);
            return;
        }
        terminal.scroll_offset = 0;

        if (key == MWKEY_ENTER) {
            char command[TERM_COLS + 1];
            char echo_line[TERM_COLS + 32];

            strncpy(command, terminal.input, sizeof(command) - 1);
            command[sizeof(command) - 1] = '\0';
            if (command[0] != '\0') {
                if (terminal.history_count < TERM_HISTORY_MAX) {
                    (void)snprintf(terminal.history[terminal.history_count++],
                                   TERM_COLS + 1, "%s", command);
                } else {
                    memmove(terminal.history[0], terminal.history[1],
                            (size_t)(TERM_HISTORY_MAX - 1) * sizeof(terminal.history[0]));
                    (void)snprintf(terminal.history[TERM_HISTORY_MAX - 1],
                                   TERM_COLS + 1, "%s", command);
                }
            }
            terminal.history_pos = terminal.history_count;
            (void)snprintf(echo_line, sizeof(echo_line), "%s$ %s\n",
                           mw_fs_cwd(), command);
            terminal_print(&terminal, echo_line);
            terminal.input[0] = '\0';
            terminal.input_length = 0;
            terminal_execute(&terminal, command);
        } else if (key == MWKEY_UP) {
            if (terminal.history_pos > 0) {
                terminal.history_pos--;
                (void)snprintf(terminal.input, sizeof(terminal.input), "%s",
                               terminal.history[terminal.history_pos]);
                terminal.input_length = (int)strlen(terminal.input);
            }
        } else if (key == MWKEY_DOWN) {
            if (terminal.history_pos + 1 < terminal.history_count) {
                terminal.history_pos++;
                (void)snprintf(terminal.input, sizeof(terminal.input), "%s",
                               terminal.history[terminal.history_pos]);
                terminal.input_length = (int)strlen(terminal.input);
            } else {
                terminal.history_pos = terminal.history_count;
                terminal.input[0] = '\0';
                terminal.input_length = 0;
            }
        } else if (key == MWKEY_BACKSPACE) {
            if (terminal.input_length > 0)
                terminal.input[--terminal.input_length] = '\0';
        } else if (key == 12) {
            terminal.line_count = 0;
        } else if (key >= 32 && key < 127) {
            if (terminal.input_length < TERM_COLS) {
                terminal.input[terminal.input_length++] = (char)key;
                terminal.input[terminal.input_length] = '\0';
            }
        }
        terminal_draw(&terminal);
    }
}

static void terminal_open(mw_app *app)
{
    app->x = 188;
    app->y = 48;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       TERM_WIDTH, TERM_HEIGHT, MW_COLOR_TERM_BG))
        return;
    terminal.app = app;
    if (terminal.line_count == 0) {
        terminal_push_line(&terminal, "ReUnix UTerminal  (Research Unix V7 IA-32)");
        terminal_push_line(&terminal, "Type 'help' for built-in V7/V10 shell commands.");
    }
    GrSetFocus(app->wid);
    terminal_draw(&terminal);
}

static void terminal_close(mw_app *app)
{
    (void)app;
    terminal.app = NULL;
}

static void terminal_draw_cb(mw_app *app)
{
    terminal_draw((terminal_state *)app->data);
}

void mw_terminal_run_command(const char *cmd)
{
    char echo_line[TERM_COLS + 48];
    char cmd_buf[TERM_COLS + 1];

    mw_app_launch("terminal");
    if (cmd == NULL || cmd[0] == '\0' || !terminal_app.open)
        return;
    (void)snprintf(cmd_buf, sizeof(cmd_buf), "%s", cmd);
    if (terminal.history_count < TERM_HISTORY_MAX) {
        (void)snprintf(terminal.history[terminal.history_count++],
                       TERM_COLS + 1, "%s", cmd_buf);
    }
    terminal.history_pos = terminal.history_count;
    (void)snprintf(echo_line, sizeof(echo_line), "%s$ %s\n", mw_fs_cwd(), cmd_buf);
    terminal_print(&terminal, echo_line);
    terminal_execute(&terminal, cmd_buf);
    terminal_draw(&terminal);
}

void mw_terminal_register(void)
{
    memset(&terminal_app, 0, sizeof(terminal_app));
    memset(&terminal, 0, sizeof(terminal));
    terminal_app.id = "terminal";
    terminal_app.title = "UTerminal";
    terminal_app.subtitle = "In-process V7 shell";
    terminal_app.data = &terminal;
    terminal_app.open_window = terminal_open;
    terminal_app.draw = terminal_draw_cb;
    terminal_app.event = terminal_event;
    terminal_app.close = terminal_close;
    mw_app_register(&terminal_app);
}
