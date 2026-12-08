/* ReUnix project code; not part of original Research Unix V7. */

#ifndef REUNIX_V10_CURSES_H
#define REUNIX_V10_CURSES_H

#define CUR_A_NORMAL 0
#define CUR_A_REVERSE 1

#define CUR_MAX_ROWS 50
#define CUR_MAX_COLS 132

typedef struct v10_window {
    int maxy;
    int maxx;
    int cury;
    int curx;
    int begy;
    int begx;
    char **text;
    char **attr;
    char *dirty;
} WINDOW;

extern WINDOW *stdscr;

int initscr(void);
int endwin(void);
WINDOW *newwin(int rows, int cols, int begy, int begx);
int delwin(WINDOW *win);
int mvwin(WINDOW *win, int y, int x);
WINDOW *subwin(WINDOW *win, int rows, int cols, int begy, int begx);
int cbreak(void);
int nocbreak(void);
int echo(void);
int noecho(void);
int raw(void);
int noraw(void);
int move(int y, int x);
int addch(int ch);
int addstr(const char *str);
int printw(const char *format, ...);
int clear(void);
int erase(void);
int clrtoeol(void);
int clrtobot(void);
int refresh(void);
int getch(void);
int mvgetch(int y, int x);
int standout(void);
int standend(void);
int attron(int attrs);
int attroff(int attrs);
int attrset(int attrs);
int inch(void);
int mvaddch(int y, int x, int ch);
int mvaddstr(int y, int x, const char *str);
int mvprintw(int y, int x, const char *format, ...);
int wmove(WINDOW *win, int y, int x);
int waddch(WINDOW *win, int ch);
int waddstr(WINDOW *win, const char *str);
int wprintw(WINDOW *win, const char *format, ...);
int werase(WINDOW *win);
int wclrtoeol(WINDOW *win);
int wclrtobot(WINDOW *win);
int wrefresh(WINDOW *win);
int wnoutrefresh(WINDOW *win);
int insch(int ch);
int delch(void);
int insertln(void);
int deleteln(void);
int scroll(void);
int box(WINDOW *win, int vertical, int horizontal);
int napms(int milliseconds);
int getstr(char *str);

#endif
