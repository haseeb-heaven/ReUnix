/* ReUnix project code; not part of original Research Unix V7. */

#ifndef REUNIX_V10_TERMLIB_H
#define REUNIX_V10_TERMLIB_H

/* Minimal termcap interface compatible with the V10 libtermlib callers. */

int tgetent(char *bp, const char *name);
int tgetflag(const char *id);
int tgetnum(const char *id);
char *tgetstr(const char *id, char **area);
char *tgoto(const char *cap, int col, int row);
int tputs(const char *cp, int affcnt, int (*outc)(int));

#endif
