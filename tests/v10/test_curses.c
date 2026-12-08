/* ReUnix project code; not part of original Research Unix V7. */
/* Host test for the libcurses subset: draws to a file and checks the
 * rendered text plus termcap cursor addressing. */

#include <curses.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define OUTPUT_CAPACITY 8192

int main(void)
{
    char path[] = "/tmp/reunix-curses-XXXXXX";
    char content[OUTPUT_CAPACITY];
    int saved_stdout;
    int fd;
    FILE *fp;
    size_t length;

    if (setenv("TERM", "test", 1) != 0 ||
        setenv("TERMCAP", "test|test terminal:co#80:li#24:cl=\\E[H\\E[J:cm=\\E[%d;%dH:ce=\\E[K:so=\\E[7m:se=\\E[0m:", 1) != 0) {
        fprintf(stderr, "cannot set the terminal environment\n");
        return 1;
    }
    fd = mkstemp(path);
    if (fd < 0) {
        fprintf(stderr, "cannot create the output file\n");
        return 1;
    }
    saved_stdout = dup(STDOUT_FILENO);
    if (saved_stdout < 0 || dup2(fd, STDOUT_FILENO) < 0) {
        fprintf(stderr, "cannot redirect stdout\n");
        close(fd);
        return 1;
    }
    close(fd);

    (void)initscr();
    (void)noecho();
    (void)cbreak();
    (void)addstr("hello");
    (void)move(2, 3);
    (void)addstr("world");
    (void)refresh();

    /* Extended API: insert/delete, attributes, box and line scrolling. */
    (void)move(10, 5);
    (void)addstr("hello");
    (void)move(10, 6);
    (void)insch('X');
    (void)move(10, 5);
    (void)delch();
    (void)move(10, 10);
    (void)attron(CUR_A_REVERSE);
    (void)addstr("R");
    (void)attroff(CUR_A_REVERSE);
    (void)insertln();
    (void)deleteln();
    (void)box(stdscr, 0, 0);
    {
        WINDOW *panel = newwin(5, 20, 5, 10);
        if (panel == NULL || waddstr(panel, "sub") != 0 || wrefresh(panel) != 0 ||
            delwin(panel) != 0) {
            fprintf(stderr, "subwindow operations failed\n");
            return 1;
        }
    }
    (void)refresh();
    (void)endwin();

    if (dup2(saved_stdout, STDOUT_FILENO) < 0) {
        fprintf(stderr, "cannot restore stdout\n");
        return 1;
    }
    close(saved_stdout);

    fp = fopen(path, "r");
    if (fp == NULL) {
        fprintf(stderr, "cannot read the output file\n");
        return 1;
    }
    length = fread(content, 1, sizeof(content) - 1, fp);
    fclose(fp);
    unlink(path);
    content[length] = '\0';

    if (strstr(content, "hello") == NULL || strstr(content, "world") == NULL) {
        fprintf(stderr, "rendered text missing: %s\n", content);
        return 1;
    }
    if (strstr(content, "\033[2;3H") == NULL) {
        fprintf(stderr, "cursor addressing missing: %s\n", content);
        return 1;
    }
    if (strstr(content, "\033[5;10Hsub") == NULL) {
        fprintf(stderr, "subwindow addressing missing: %s\n", content);
        return 1;
    }
    if (strstr(content, "Xello") == NULL || strstr(content, "+---") == NULL ||
        strstr(content, "\033[7mR\033[0m") == NULL) {
        fprintf(stderr, "extended curses output missing: %s\n", content);
        return 1;
    }
    printf("v10-curses passed\n");
    return 0;
}
