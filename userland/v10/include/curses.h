/* ReUnix project code; not part of original Research Unix V7. */

#ifndef REUNIX_V10_CURSES_H
#define REUNIX_V10_CURSES_H

#define CUR_MAX_ROWS 50
#define CUR_MAX_COLS 132

#define CUR_A_NORMAL 0
#define CUR_A_REVERSE 1

typedef struct v10_window {
    int maxy;
    int maxx;
    int cury;
    int curx;
    char text[CUR_MAX_ROWS][CUR_MAX_COLS];
    char attr[CUR_MAX_ROWS][CUR_MAX_COLS];
    char dirty[CUR_MAX_ROWS];
} WINDOW;

extern WINDOW *stdscr;

int initscr(void);
int endwin(void);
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
int standout(void);
int standend(void);

#endif
