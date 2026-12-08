/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 subset of Research Unix V10 libcurses with multiple windows. */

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

WINDOW *stdscr;
static int window_attr = CUR_A_NORMAL;
static int tty_saved;
static int term_ready;
static int term_rows = 24;
static int term_cols = 80;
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

static void free_window(WINDOW *win)
{
    if (win == NULL) {
        return;
    }
    for (int y = 0; y < win->maxy; y++) {
        free(win->text[y]);
        free(win->attr[y]);
    }
    free(win->text);
    free(win->attr);
    free(win->dirty);
    free(win);
}

static WINDOW *alloc_window(int rows, int cols, int begy, int begx)
{
    WINDOW *win;

    if (rows <= 0 || cols <= 0) {
        return NULL;
    }
    win = (WINDOW *)calloc(1, sizeof(*win));
    if (win == NULL) {
        return NULL;
    }
    win->maxy = rows;
    win->maxx = cols;
    win->begy = begy;
    win->begx = begx;
    win->text = (char **)calloc((size_t)rows, sizeof(char *));
    win->attr = (char **)calloc((size_t)rows, sizeof(char *));
    win->dirty = (char *)calloc((size_t)rows, 1);
    if (win->text == NULL || win->attr == NULL || win->dirty == NULL) {
        free_window(win);
        return NULL;
    }
    for (int y = 0; y < rows; y++) {
        win->text[y] = (char *)malloc((size_t)cols);
        win->attr[y] = (char *)malloc((size_t)cols);
        if (win->text[y] == NULL || win->attr[y] == NULL) {
            free_window(win);
            return NULL;
        }
        memset(win->text[y], ' ', (size_t)cols);
        memset(win->attr[y], CUR_A_NORMAL, (size_t)cols);
        win->dirty[y] = 1;
    }
    return win;
}

static void load_terminal(void)
{
    const char *term = getenv("TERM");
    char *area = NULL;

    if (term == NULL || term[0] == '\0') {
        term = "dumb";
    }
    if (tgetent(tc_entry, term) <= 0) {
        return;
    }
    {
        int lines = tgetnum("li");
        int cols = tgetnum("co");

        if (lines > 0 && lines <= CUR_MAX_ROWS) {
            term_rows = lines;
        }
        if (cols > 0 && cols <= CUR_MAX_COLS) {
            term_cols = cols;
        }
    }
    cap_cl = tgetstr("cl", &area);
    cap_cm = tgetstr("cm", &area);
    cap_ce = tgetstr("ce", &area);
    cap_so = tgetstr("so", &area);
    cap_se = tgetstr("se", &area);
    cap_ho = tgetstr("ho", &area);
    term_ready = 1;
}

int initscr(void)
{
    if (stdscr != NULL) {
        return 0;
    }
    load_terminal();
    stdscr = alloc_window(term_rows, term_cols, 0, 0);
    if (stdscr == NULL) {
        return -1;
    }
    if (tty_get(&cur_saved_tty) == 0) {
        tty_saved = 1;
    }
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

WINDOW *newwin(int rows, int cols, int begy, int begx)
{
    if (stdscr == NULL || rows <= 0 || cols <= 0 || begy < 0 || begx < 0 ||
        begy + rows > stdscr->maxy || begx + cols > stdscr->maxx) {
        return NULL;
    }
    return alloc_window(rows, cols, begy, begx);
}

int delwin(WINDOW *win)
{
    if (win == NULL || win == stdscr) {
        return -1;
    }
    free_window(win);
    return 0;
}

int mvwin(WINDOW *win, int y, int x)
{
    if (win == NULL || y < 0 || x < 0 ||
        y + win->maxy > stdscr->maxy || x + win->maxx > stdscr->maxx) {
        return -1;
    }
    win->begy = y;
    win->begx = x;
    for (int row = 0; row < win->maxy; row++) {
        win->dirty[row] = 1;
    }
    return 0;
}

/* Overlapping windows would share storage; this subset does not implement it. */
WINDOW *subwin(WINDOW *win, int rows, int cols, int begy, int begx)
{
    (void)win;
    (void)rows;
    (void)cols;
    (void)begy;
    (void)begx;
    return NULL;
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

int cbreak(void) { return change_flags(CUR_CBREAK, 0); }
int nocbreak(void) { return change_flags(0, CUR_CBREAK); }
int echo(void) { return change_flags(CUR_ECHO, 0); }
int noecho(void) { return change_flags(0, CUR_ECHO); }
int raw(void) { return change_flags(CUR_RAW, 0); }
int noraw(void) { return change_flags(0, CUR_RAW); }

int wmove(WINDOW *win, int y, int x)
{
    if (win == NULL || y < 0 || y >= win->maxy || x < 0 || x >= win->maxx) {
        return -1;
    }
    win->cury = y;
    win->curx = x;
    return 0;
}

int move(int y, int x)
{
    return wmove(stdscr, y, x);
}

static void mark_line(WINDOW *win, int y)
{
    if (y >= 0 && y < win->maxy) {
        win->dirty[y] = 1;
    }
}

int waddch(WINDOW *win, int ch)
{
    unsigned char byte = (unsigned char)ch;

    if (win == NULL) {
        return -1;
    }
    if (byte == '\n') {
        win->curx = 0;
        if (win->cury + 1 < win->maxy) {
            win->cury++;
        }
        return 0;
    }
    if (byte == '\r') {
        win->curx = 0;
        return 0;
    }
    if (byte == '\b') {
        if (win->curx > 0) {
            win->curx--;
        }
        return 0;
    }
    if (byte == '\t') {
        do {
            (void)waddch(win, ' ');
        } while ((win->curx & 7) != 0);
        return 0;
    }
    win->text[win->cury][win->curx] = (char)byte;
    win->attr[win->cury][win->curx] = (char)window_attr;
    mark_line(win, win->cury);
    if (++win->curx >= win->maxx) {
        win->curx = 0;
        if (win->cury + 1 < win->maxy) {
            win->cury++;
        }
    }
    return 0;
}

int addch(int ch)
{
    return waddch(stdscr, ch);
}

int waddstr(WINDOW *win, const char *str)
{
    if (str == NULL) {
        return -1;
    }
    while (*str != '\0') {
        (void)waddch(win, *str++);
    }
    return 0;
}

int addstr(const char *str)
{
    return waddstr(stdscr, str);
}

int wprintw(WINDOW *win, const char *format, ...)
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
    return waddstr(win, buffer);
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

int attron(int attrs) { window_attr |= attrs; return 0; }
int attroff(int attrs) { window_attr &= ~attrs; return 0; }
int attrset(int attrs) { window_attr = attrs; return 0; }

int werase(WINDOW *win)
{
    if (win == NULL) {
        return -1;
    }
    for (int y = 0; y < win->maxy; y++) {
        memset(win->text[y], ' ', (size_t)win->maxx);
        memset(win->attr[y], CUR_A_NORMAL, (size_t)win->maxx);
        win->dirty[y] = 1;
    }
    win->cury = 0;
    win->curx = 0;
    return 0;
}

int erase(void) { return werase(stdscr); }
int clear(void) { return werase(stdscr); }

int wclrtoeol(WINDOW *win)
{
    if (win == NULL) {
        return -1;
    }
    for (int x = win->curx; x < win->maxx; x++) {
        win->text[win->cury][x] = ' ';
    }
    mark_line(win, win->cury);
    return 0;
}

int clrtoeol(void) { return wclrtoeol(stdscr); }

int wclrtobot(WINDOW *win)
{
    if (win == NULL) {
        return -1;
    }
    (void)wclrtoeol(win);
    for (int y = win->cury + 1; y < win->maxy; y++) {
        memset(win->text[y], ' ', (size_t)win->maxx);
        win->dirty[y] = 1;
    }
    return 0;
}

int clrtobot(void) { return wclrtobot(stdscr); }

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

int wrefresh(WINDOW *win)
{
    int attribute = CUR_A_NORMAL;

    if (win == NULL) {
        return -1;
    }
    for (int y = 0; y < win->maxy; y++) {
        int last = win->maxx;
        int first = 0;

        if (!win->dirty[y]) {
            continue;
        }
        while (last > 0 && win->text[y][last - 1] == ' ') {
            last--;
        }
        while (first < last && win->text[y][first] == ' ') {
            first++;
        }
        if (cap_cm != NULL) {
            tputs(tgoto(cap_cm, win->begx + first, win->begy + y), 1, cur_out);
        } else if (win->begy + y == 0 && cap_ho != NULL) {
            tputs(cap_ho, 1, cur_out);
        } else if (win->begy + y > 0) {
            putchar('\r');
            putchar('\n');
        }
        for (int x = first; x < last; x++) {
            emit_attr(win->attr[y][x], &attribute);
            putchar(win->text[y][x]);
        }
        emit_attr(CUR_A_NORMAL, &attribute);
        if (cap_ce != NULL) {
            tputs(cap_ce, 1, cur_out);
        }
        win->dirty[y] = 0;
    }
    fflush(stdout);
    return 0;
}

int wnoutrefresh(WINDOW *win)
{
    return wrefresh(win);
}

int refresh(void)
{
    return wrefresh(stdscr);
}

int inch(void)
{
    return (unsigned char)stdscr->text[stdscr->cury][stdscr->curx];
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

int mvgetch(int y, int x)
{
    if (move(y, x) != 0) {
        return -1;
    }
    return getch();
}

int mvaddch(int y, int x, int ch)
{
    if (move(y, x) != 0) {
        return -1;
    }
    return addch(ch);
}

int mvaddstr(int y, int x, const char *str)
{
    if (move(y, x) != 0) {
        return -1;
    }
    return addstr(str);
}

int mvprintw(int y, int x, const char *format, ...)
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
    return mvaddstr(y, x, buffer);
}

int insch(int ch)
{
    int row = stdscr->cury;
    int column = stdscr->curx;

    for (int x = stdscr->maxx - 1; x > column; x--) {
        stdscr->text[row][x] = stdscr->text[row][x - 1];
        stdscr->attr[row][x] = stdscr->attr[row][x - 1];
    }
    stdscr->text[row][column] = (char)ch;
    stdscr->attr[row][column] = (char)window_attr;
    mark_line(stdscr, row);
    if (stdscr->curx + 1 < stdscr->maxx) {
        stdscr->curx++;
    }
    return 0;
}

int delch(void)
{
    int row = stdscr->cury;

    for (int x = stdscr->curx; x + 1 < stdscr->maxx; x++) {
        stdscr->text[row][x] = stdscr->text[row][x + 1];
        stdscr->attr[row][x] = stdscr->attr[row][x + 1];
    }
    stdscr->text[row][stdscr->maxx - 1] = ' ';
    stdscr->attr[row][stdscr->maxx - 1] = CUR_A_NORMAL;
    mark_line(stdscr, row);
    return 0;
}

int insertln(void)
{
    int row = stdscr->cury;

    for (int y = stdscr->maxy - 1; y > row; y--) {
        memcpy(stdscr->text[y], stdscr->text[y - 1], (size_t)stdscr->maxx);
        memcpy(stdscr->attr[y], stdscr->attr[y - 1], (size_t)stdscr->maxx);
        stdscr->dirty[y] = 1;
    }
    memset(stdscr->text[row], ' ', (size_t)stdscr->maxx);
    memset(stdscr->attr[row], CUR_A_NORMAL, (size_t)stdscr->maxx);
    mark_line(stdscr, row);
    return 0;
}

int deleteln(void)
{
    int row = stdscr->cury;

    for (int y = row; y + 1 < stdscr->maxy; y++) {
        memcpy(stdscr->text[y], stdscr->text[y + 1], (size_t)stdscr->maxx);
        memcpy(stdscr->attr[y], stdscr->attr[y + 1], (size_t)stdscr->maxx);
        stdscr->dirty[y] = 1;
    }
    memset(stdscr->text[stdscr->maxy - 1], ' ', (size_t)stdscr->maxx);
    memset(stdscr->attr[stdscr->maxy - 1], CUR_A_NORMAL, (size_t)stdscr->maxx);
    mark_line(stdscr, stdscr->maxy - 1);
    return 0;
}

int scroll(void)
{
    for (int y = 0; y + 1 < stdscr->maxy; y++) {
        memcpy(stdscr->text[y], stdscr->text[y + 1], (size_t)stdscr->maxx);
        memcpy(stdscr->attr[y], stdscr->attr[y + 1], (size_t)stdscr->maxx);
        stdscr->dirty[y] = 1;
    }
    memset(stdscr->text[stdscr->maxy - 1], ' ', (size_t)stdscr->maxx);
    memset(stdscr->attr[stdscr->maxy - 1], CUR_A_NORMAL, (size_t)stdscr->maxx);
    mark_line(stdscr, stdscr->maxy - 1);
    return 0;
}

int box(WINDOW *win, int vertical, int horizontal)
{
    int rows;
    int cols;
    char v;
    char h;

    if (win == NULL) {
        return -1;
    }
    rows = win->maxy;
    cols = win->maxx;
    v = vertical != 0 ? (char)vertical : '|';
    h = horizontal != 0 ? (char)horizontal : '-';

    (void)wmove(win, 0, 0);
    (void)waddch(win, '+');
    for (int x = 1; x < cols - 1; x++) {
        (void)wmove(win, 0, x);
        (void)waddch(win, h);
        (void)wmove(win, rows - 1, x);
        (void)waddch(win, h);
    }
    (void)wmove(win, 0, cols - 1);
    (void)waddch(win, '+');
    (void)wmove(win, rows - 1, 0);
    (void)waddch(win, '+');
    (void)wmove(win, rows - 1, cols - 1);
    (void)waddch(win, '+');
    for (int y = 1; y < rows - 1; y++) {
        (void)wmove(win, y, 0);
        (void)waddch(win, v);
        (void)wmove(win, y, cols - 1);
        (void)waddch(win, v);
    }
    (void)wmove(win, 1, 1);
    return 0;
}

int napms(int milliseconds)
{
    volatile int spin = 0;
    int iterations = milliseconds > 0 ? milliseconds * 200 : 1;

    for (int i = 0; i < iterations; i++) {
        spin++;
    }
    return 0;
}

int getstr(char *str)
{
    int length = 0;
    int ch;

    if (str == NULL) {
        return -1;
    }
    while ((ch = getch()) >= 0) {
        if (ch == '\n' || ch == '\r') {
            break;
        }
        if (ch == '\b' || ch == 0177) {
            if (length > 0) {
                length--;
                if (stdscr->curx > 0) {
                    stdscr->curx--;
                }
                (void)delch();
            }
            continue;
        }
        str[length++] = (char)ch;
        (void)addch(ch);
    }
    str[length] = '\0';
    return 0;
}
