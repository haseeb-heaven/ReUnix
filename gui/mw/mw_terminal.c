/* ReUnix project code; not part of original Research Unix V7.
 *
 * Graphical terminal.  The interpreter is built in: commands run through the
 * V7 system calls in this process, so no userland binary is exec'd.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_fs.h"
#include "mw/mw_shellutil.h"
#include "mw/mw_ui.h"

#define TERM_COLS 62
#define TERM_ROWS 13
#define TERM_WIDTH 460
#define TERM_HEIGHT 264
#define TERM_LINE_HEIGHT 16

typedef struct terminal_state {
    mw_app *app;
    char lines[TERM_ROWS][TERM_COLS + 1];
    int line_count;
    char input[TERM_COLS + 1];
    int input_length;
} terminal_state;

static mw_app terminal_app;
static terminal_state terminal;

static void terminal_draw(terminal_state *state);

static void terminal_push_line(terminal_state *state, const char *text)
{
    int length = (int)strlen(text);

    if (length > TERM_COLS)
        length = TERM_COLS;
    if (state->line_count == TERM_ROWS) {
        memmove(state->lines[0], state->lines[1],
                (size_t)(TERM_ROWS - 1) * sizeof(state->lines[0]));
        state->line_count--;
    }
    memcpy(state->lines[state->line_count], text, (size_t)length);
    state->lines[state->line_count][length] = '\0';
    state->line_count++;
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

static void terminal_fill(terminal_state *state, GR_COLOR color)
{
    mw_fill_rect(state->app->wid, mw_gc, 0, 0, TERM_WIDTH, TERM_HEIGHT, color);
}

static void terminal_draw(terminal_state *state)
{
    char prompt[TERM_COLS + 1];
    int index;
    int top;

    terminal_fill(state, MW_COLOR_TERM_BG);
    mw_draw_text(state->app->wid, mw_gc, 8, 4, "ReUnix shell  (V7 built-ins, type help)",
                 MW_COLOR_TERM_DIM);

    top = state->line_count > TERM_ROWS ? state->line_count - TERM_ROWS : 0;
    for (index = top; index < state->line_count; index++) {
        mw_draw_text_limited(state->app->wid, mw_gc, 8,
                             TERM_LINE_HEIGHT + (index - top) * TERM_LINE_HEIGHT,
                             state->lines[index], TERM_COLS, MW_COLOR_TERM_FG);
    }

    (void)snprintf(prompt, sizeof(prompt), "%s$", mw_fs_cwd());
    mw_draw_text_limited(state->app->wid, mw_gc, 8,
                         TERM_LINE_HEIGHT + TERM_ROWS * TERM_LINE_HEIGHT, prompt, TERM_COLS,
                         MW_COLOR_TERM_DIM);
    mw_draw_text_limited(state->app->wid, mw_gc,
                         8 + (int)strlen(prompt) * mw_char_width + 6,
                         TERM_LINE_HEIGHT + TERM_ROWS * TERM_LINE_HEIGHT, state->input,
                         TERM_COLS, MW_COLOR_TERM_FG);
    GrFlush();
}

static void command_help(terminal_state *state)
{
    terminal_print(state, "ls cd pwd cat echo date rm touch help clear\n");
}

static void command_ls(terminal_state *state, int argc, char **argv)
{
    mw_dir_entry entries[MW_FS_MAX_ENTRIES];
    char line[TERM_COLS + 1];
    const char *path = argc > 1 ? argv[1] : ".";
    int used = 0;
    int count;
    int index;

    count = mw_fs_listdir(path, entries, MW_FS_MAX_ENTRIES);
    if (count < 0) {
        terminal_print(state, "ls: cannot open directory\n");
        return;
    }
    if (count == 0) {
        terminal_print(state, "(empty)\n");
        return;
    }
    line[0] = '\0';
    for (index = 0; index < count; index++) {
        int needed = (int)strlen(entries[index].name) + (entries[index].is_dir ? 1 : 0);

        if (used + needed + 1 >= TERM_COLS && used > 0) {
            line[used] = '\0';
            terminal_print(state, line);
            terminal_print(state, "\n");
            used = 0;
        }
        if (used > 0)
            line[used++] = ' ';
        memcpy(line + used, entries[index].name, strlen(entries[index].name));
        used += (int)strlen(entries[index].name);
        if (entries[index].is_dir)
            line[used++] = '/';
        line[used] = '\0';
    }
    if (used > 0) {
        terminal_print(state, line);
        terminal_print(state, "\n");
    }
}

static void command_cat(terminal_state *state, int argc, char **argv)
{
    static char content[MW_FS_MAX_FILE];

    if (argc < 2) {
        terminal_print(state, "cat: missing file\n");
        return;
    }
    if (mw_fs_readfile(argv[1], content, (int)sizeof(content)) < 0) {
        terminal_print(state, "cat: cannot read file\n");
        return;
    }
    terminal_print(state, content);
    if (content[0] != '\0' && content[strlen(content) - 1] != '\n')
        terminal_print(state, "\n");
}

static void command_echo(terminal_state *state, int argc, char **argv)
{
    char line[TERM_COLS + 1];
    int used = 0;
    int index;

    for (index = 1; index < argc; index++) {
        int length = (int)strlen(argv[index]);

        if (used + length + 2 > TERM_COLS)
            break;
        if (used > 0)
            line[used++] = ' ';
        memcpy(line + used, argv[index], (size_t)length);
        used += length;
    }
    line[used] = '\0';
    terminal_print(state, line);
    terminal_print(state, "\n");
}

static void command_date(terminal_state *state)
{
    static const char *const weekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char *const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    int32_t now = mw_local_time(NULL);
    int days = (int)(now / 86400L);
    int seconds = (int)(now % 86400L);
    int weekday = (days + 4) % 7;
    int year = 1970;
    int month = 0;
    int month_days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int day_of_year = days;
    int day;
    char line[TERM_COLS + 1];

    if (weekday < 0)
        weekday += 7;
    for (;;) {
        int year_days = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 366 : 365;

        if (day_of_year < year_days)
            break;
        day_of_year -= year_days;
        year++;
    }
    if (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))
        month_days[1] = 29;
    while (month < 11 && day_of_year >= month_days[month]) {
        day_of_year -= month_days[month];
        month++;
    }
    day = day_of_year + 1;
    (void)snprintf(line, sizeof(line), "%s %s %2d %02d:%02d:%02d %d\n", weekdays[weekday],
                   months[month], day, seconds / 3600, (seconds % 3600) / 60, seconds % 60,
                   year);
    terminal_print(state, line);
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

    if (strcmp(argv[0], "help") == 0)
        command_help(state);
    else if (strcmp(argv[0], "ls") == 0)
        command_ls(state, argc, argv);
    else if (strcmp(argv[0], "cd") == 0) {
        const char *target = argc > 1 ? argv[1] : "/";

        if (mw_fs_chdir(target) < 0)
            terminal_print(state, "cd: no such directory\n");
    } else if (strcmp(argv[0], "pwd") == 0) {
        terminal_print(state, mw_fs_cwd());
        terminal_print(state, "\n");
    } else if (strcmp(argv[0], "cat") == 0)
        command_cat(state, argc, argv);
    else if (strcmp(argv[0], "echo") == 0)
        command_echo(state, argc, argv);
    else if (strcmp(argv[0], "date") == 0)
        command_date(state);
    else if (strcmp(argv[0], "rm") == 0) {
        char resolved[MW_PATH_MAX];

        if (argc < 2) {
            terminal_print(state, "rm: missing file\n");
        } else {
            mw_fs_resolve(resolved, (int)sizeof(resolved), argv[1]);
            if (v7_unlink(resolved) < 0)
                terminal_print(state, "rm: cannot remove\n");
        }
    } else if (strcmp(argv[0], "touch") == 0) {
        char resolved[MW_PATH_MAX];
        int descriptor;

        if (argc < 2) {
            terminal_print(state, "touch: missing file\n");
            return;
        }
        mw_fs_resolve(resolved, (int)sizeof(resolved), argv[1]);
        descriptor = v7_creat(resolved, 0644);
        if (descriptor < 0)
            terminal_print(state, "touch: cannot create\n");
        else
            (void)v7_close(descriptor);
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
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY key = event->keystroke.ch;

        if (key == MWKEY_ENTER) {
            char command[TERM_COLS + 1];

            strncpy(command, terminal.input, sizeof(command) - 1);
            command[sizeof(command) - 1] = '\0';
            terminal_print(&terminal, mw_fs_cwd());
            terminal_print(&terminal, "$ ");
            terminal_print(&terminal, command);
            terminal_print(&terminal, "\n");
            terminal.input[0] = '\0';
            terminal.input_length = 0;
            terminal_execute(&terminal, command);
        } else if (key == MWKEY_BACKSPACE) {
            if (terminal.input_length > 0)
                terminal.input[--terminal.input_length] = '\0';
        } else if (key == 12) { /* Ctrl-L */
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
    app->x = 48;
    app->y = 48;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       TERM_WIDTH, TERM_HEIGHT, MW_COLOR_TERM_BG))
        return;
    terminal.app = app;
    if (terminal.line_count == 0) {
        terminal_push_line(&terminal, "ReUnix desktop shell.");
        terminal_push_line(&terminal, "Commands: help ls cd pwd cat echo date rm touch clear");
    }
    GrSetFocus(app->wid);
    terminal_draw(&terminal);
}

static void terminal_close(mw_app *app)
{
    (void)app;
    terminal.app = NULL;
}

static void terminal_register_app(void)
{
    memset(&terminal_app, 0, sizeof(terminal_app));
    memset(&terminal, 0, sizeof(terminal));
    terminal_app.id = "terminal";
    terminal_app.title = "Terminal";
    terminal_app.data = &terminal;
    terminal_app.open_window = terminal_open;
    terminal_app.event = terminal_event;
    terminal_app.close = terminal_close;
    mw_app_register(&terminal_app);
}

void mw_terminal_register(void)
{
    terminal_register_app();
}
