/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 subset of Research Unix V10 libcurses. */

#include "curses.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "termlib.h"

#define CUR_CBREAK 02
#define CUR_ECHO 010
#define CUR_RAW 040

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>

struct cur_ttiocb {
    char ioc_ispeed;
    char ioc_ospeed;
    char ioc_erase;
    char ioc_kill;
    int ioc_flags;
};

#define CUR_TIOCGETP (('t' << 8) | 8)
#define CUR_TIOCSETP (('t' << 8) | 9)

static struct cur_ttiocb cur_saved_tty;

static int tty_get(void *buffer)
{
    return v7_ioctl(0, CUR_TIOCGETP, buffer);
}

static int tty_set(void *buffer)
{
    return v7_ioctl(0, CUR_TIOCSETP, buffer);
}
#else
#include <termios.h>
#include <unistd.h>

static struct termios cur_saved_tty;

static int tty_get(void *buffer)
{
    return tcgetattr(STDIN_FILENO, (struct termios *)buffer);
}

static int tty_set(void *buffer)
{
    return tcsetattr(STDIN_FILENO, TCSANOW, (const struct termios *)buffer);
}
#endif

static WINDOW std_window;
WINDOW *stdscr = &std_window;
static int window_attr = CUR_A_NORMAL;

static int tty_saved;
static int term_ready;
static char tc_entry[1024];
static char *cap_cl;
static char *cap_cm;
static char *cap_ce;
static char *cap_so;
static char *cap_se;
static char *cap_ho;

static int cur_out(int ch)
{
    return putchar(ch);
}

static void window_init(void)
{
    memset(stdscr, 0, sizeof(*stdscr));
    stdscr->maxy = 24;
    stdscr->maxx = 80;
    for (int y = 0; y < CUR_MAX_ROWS; y++) {
        memset(stdscr->text[y], ' ', CUR_MAX_COLS);
        stdscr->dirty[y] = 1;
    }
}

static void load_terminal(void)
{
    const char *term = getenv("TERM");

    if (term == NULL || term[0] == '\0') {
        term = "dumb";
    }
    if (tgetent(tc_entry, term) <= 0) {
        return;
    }
    {
        int lines = tgetnum("li");
        int cols = tgetnum("co");
        char *area = NULL;

        if (lines > 0 && lines <= CUR_MAX_ROWS) {
            stdscr->maxy = lines;
        }
        if (cols > 0 && cols <= CUR_MAX_COLS) {
            stdscr->maxx = cols;
        }
        cap_cl = tgetstr("cl", &area);
        cap_cm = tgetstr("cm", &area);
        cap_ce = tgetstr("ce", &area);
        cap_so = tgetstr("so", &area);
        cap_se = tgetstr("se", &area);
        cap_ho = tgetstr("ho", &area);
    }
    term_ready = 1;
}

int initscr(void)
{
    window_init();
    load_terminal();
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    if (tty_get(&cur_saved_tty) == 0) {
        tty_saved = 1;
    }
#else
    if (tty_get(&cur_saved_tty) == 0) {
        tty_saved = 1;
    }
#endif
    if (term_ready && cap_cl != NULL) {
        tputs(cap_cl, 1, cur_out);
    }
    return 0;
}

int endwin(void)
{
    if (term_ready && cap_se != NULL) {
        tputs(cap_se, 1, cur_out);
    }
    if (tty_saved) {
        (void)tty_set(&cur_saved_tty);
        tty_saved = 0;
    }
    putchar('\n');
    fflush(stdout);
    return 0;
}

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
static int change_flags(int set, int clear)
{
    struct cur_ttiocb current;

    if (tty_saved) {
        current = cur_saved_tty;
    } else {
        memset(&current, 0, sizeof(current));
    }
    if (tty_get(&current) != 0) {
        return -1;
    }
    current.ioc_flags |= set;
    current.ioc_flags &= ~clear;
    return tty_set(&current);
}
#else
static int change_flags(int set, int clear)
{
    struct termios current;

    if (tcgetattr(STDIN_FILENO, &current) != 0) {
        return -1;
    }
    if ((set & CUR_CBREAK) != 0 || (set & CUR_RAW) != 0) {
        current.c_lflag &= ~(tcflag_t)ICANON;
    }
    if ((clear & CUR_CBREAK) != 0 && (clear & CUR_RAW) == 0) {
        current.c_lflag |= ICANON;
    }
    if ((set & CUR_ECHO) != 0) {
        current.c_lflag |= ECHO;
    }
    if ((clear & CUR_ECHO) != 0) {
        current.c_lflag &= ~(tcflag_t)ECHO;
    }
    if ((set & CUR_RAW) != 0) {
        current.c_lflag &= ~(tcflag_t)(ISIG | IEXTEN);
        current.c_iflag &= ~(tcflag_t)(IXON | ICRNL);
    }
    current.c_cc[VMIN] = 1;
    current.c_cc[VTIME] = 0;
    return tcsetattr(STDIN_FILENO, TCSANOW, &current);
}
#endif

int cbreak(void)
{
    return change_flags(CUR_CBREAK, 0);
}

int nocbreak(void)
{
    return change_flags(0, CUR_CBREAK);
}

int echo(void)
{
    return change_flags(CUR_ECHO, 0);
}

int noecho(void)
{
    return change_flags(0, CUR_ECHO);
}

int raw(void)
{
    return change_flags(CUR_RAW, 0);
}

int noraw(void)
{
    return change_flags(0, CUR_RAW);
}

int move(int y, int x)
{
    if (y < 0 || y >= stdscr->maxy || x < 0 || x >= stdscr->maxx) {
        return -1;
    }
    stdscr->cury = y;
    stdscr->curx = x;
    return 0;
}

static void mark_line(int y)
{
    if (y >= 0 && y < CUR_MAX_ROWS) {
        stdscr->dirty[y] = 1;
    }
}

int addch(int ch)
{
    unsigned char byte = (unsigned char)ch;

    if (byte == '\n') {
        stdscr->curx = 0;
        if (stdscr->cury + 1 < stdscr->maxy) {
            stdscr->cury++;
        }
        return 0;
    }
    if (byte == '\r') {
        stdscr->curx = 0;
        return 0;
    }
    if (byte == '\b') {
        if (stdscr->curx > 0) {
            stdscr->curx--;
        }
        return 0;
    }
    if (byte == '\t') {
        do {
            (void)addch(' ');
        } while ((stdscr->curx & 7) != 0);
        return 0;
    }
    stdscr->text[stdscr->cury][stdscr->curx] = (char)byte;
    stdscr->attr[stdscr->cury][stdscr->curx] = (char)window_attr;
    mark_line(stdscr->cury);
    if (++stdscr->curx >= stdscr->maxx) {
        stdscr->curx = 0;
        if (stdscr->cury + 1 < stdscr->maxy) {
            stdscr->cury++;
        }
    }
    return 0;
}

int addstr(const char *str)
{
    if (str == NULL) {
        return -1;
    }
    while (*str != '\0') {
        (void)addch(*str++);
    }
    return 0;
}

int standout(void)
{
    window_attr = CUR_A_REVERSE;
    return 0;
}

int standend(void)
{
    window_attr = CUR_A_NORMAL;
    return 0;
}

int printw(const char *format, ...)
{
    char buffer[256];
    va_list args;
    int written;

    va_start(args, format);
    written = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    if (written < 0) {
        return written;
    }
    buffer[sizeof(buffer) - 1] = '\0';
    return addstr(buffer);
}

int clear(void)
{
    return erase();
}

int erase(void)
{
    for (int y = 0; y < stdscr->maxy; y++) {
        memset(stdscr->text[y], ' ', stdscr->maxx);
        memset(stdscr->attr[y], CUR_A_NORMAL, stdscr->maxx);
        stdscr->dirty[y] = 1;
    }
    stdscr->cury = 0;
    stdscr->curx = 0;
    return 0;
}

int clrtoeol(void)
{
    for (int x = stdscr->curx; x < stdscr->maxx; x++) {
        stdscr->text[stdscr->cury][x] = ' ';
    }
    mark_line(stdscr->cury);
    return 0;
}

int clrtobot(void)
{
    (void)clrtoeol();
    for (int y = stdscr->cury + 1; y < stdscr->maxy; y++) {
        memset(stdscr->text[y], ' ', stdscr->maxx);
        stdscr->dirty[y] = 1;
    }
    return 0;
}

static void emit_attr(int attribute, int *current)
{
    if (attribute == *current) {
        return;
    }
    if (attribute == CUR_A_REVERSE && cap_so != NULL) {
        tputs(cap_so, 1, cur_out);
    } else if (cap_se != NULL) {
        tputs(cap_se, 1, cur_out);
    }
    *current = attribute;
}

int refresh(void)
{
    int attribute = CUR_A_NORMAL;

    for (int y = 0; y < stdscr->maxy; y++) {
        int last = stdscr->maxx;
        int first = 0;

        if (!stdscr->dirty[y]) {
            continue;
        }
        while (last > 0 && stdscr->text[y][last - 1] == ' ') {
            last--;
        }
        while (first < last && stdscr->text[y][first] == ' ') {
            first++;
        }
        if (cap_cm != NULL) {
            tputs(tgoto(cap_cm, first, y), 1, cur_out);
        } else if (y == 0 && cap_ho != NULL) {
            tputs(cap_ho, 1, cur_out);
        } else if (y > 0) {
            putchar('\r');
            putchar('\n');
        }
        for (int x = first; x < last; x++) {
            emit_attr(stdscr->attr[y][x], &attribute);
            putchar(stdscr->text[y][x]);
        }
        emit_attr(CUR_A_NORMAL, &attribute);
        if (cap_ce != NULL) {
            tputs(cap_ce, 1, cur_out);
        }
        stdscr->dirty[y] = 0;
    }
    fflush(stdout);
    return 0;
}

int getch(void)
{
    unsigned char ch = 0;

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    if (v7_read(0, &ch, 1) != 1) {
        return -1;
    }
#else
    if (read(STDIN_FILENO, &ch, 1) != 1) {
        return -1;
    }
#endif
    return ch;
}
