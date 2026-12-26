/* ReUnix project code; not part of original Research Unix V7 or AT&T System V sources. */
/* rd_suite2.c - ReUnix Modern desktop apps: terminal, image viewer, disk usage,
   archive manager, settings, package manager, application menu editor. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <dirent.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "rd_ui.h"

extern int grantpt(int);
extern int unlockpt(int);
extern char *ptsname(int);

/* ------------------------------------------------------------------ */
/* Native pty terminal running the real AT&T Bourne shell              */
/* ------------------------------------------------------------------ */

static int pty_open(char *slave, int slsz)
{
    int fd;
    const char *n;
    fd = open("/dev/ptmx", O_RDWR);
    if (fd < 0) return -1;
    if (grantpt(fd) != 0 || unlockpt(fd) != 0) {
        close(fd);
        return -1;
    }
    n = ptsname(fd);
    if (!n || !n[0]) {
        close(fd);
        return -1;
    }
    strncpy(slave, n, (size_t)slsz - 1);
    slave[slsz - 1] = 0;
    return fd;
}

static void term_clear(Win *w)
{
    memset(w->tlines, 0, sizeof(w->tlines));
    memset(w->tlen, 0, sizeof(w->tlen));
    w->trow = 0;
    w->tcol = 0;
    w->tscroll = 0;
    w->tesc = 0;
    w->tdirty = 1;
}

static void term_scroll(Win *w)
{
    int i;
    for (i = 0; i < 63; i++) {
        memcpy(w->tlines[i], w->tlines[i + 1], 128);
        w->tlen[i] = w->tlen[i + 1];
    }
    memset(w->tlines[63], 0, 128);
    w->tlen[63] = 0;
}

static void term_newline(Win *w)
{
    w->trow++;
    w->tcol = 0;
    if (w->trow >= 64) {
        term_scroll(w);
        w->trow = 63;
    }
}

static void term_tab(Win *w)
{
    int nc = (w->tcol / 8 + 1) * 8;
    while (w->tcol < nc && w->tcol < 127) {
        w->tlines[w->trow][w->tcol++] = ' ';
    }
    if (w->tcol > w->tlen[w->trow]) w->tlen[w->trow] = w->tcol;
}

static void term_esc_feed(Win *w, unsigned char c)
{
    if (w->tesc == 1) {
        int ok = (c == '[' || c == '(' || c == ')');
        w->tesc = ok ? 2 : 0;
        return;
    }
    if ((c >= '0' && c <= '9') || c == ';') return;
    if (c >= '@' && c <= '~') {
        w->tesc = 0;
        return;
    }
    w->tesc = (c == 27) ? 1 : 0;
}

static void term_putc(Win *w, unsigned char c)
{
    if (c == 27) { w->tesc = 1; return; }
    if (c == '\r') { w->tcol = 0; return; }
    if (c == '\n') { term_newline(w); return; }
    if (c == '\b') { if (w->tcol > 0) w->tcol--; return; }
    if (c == '\a') return;
    if (c == '\t') { term_tab(w); return; }
    if (c < 32 || c > 126) return;
    if (w->tcol >= 127) term_newline(w);
    w->tlines[w->trow][w->tcol] = (char)c;
    w->tcol++;
    if (w->tcol > w->tlen[w->trow]) w->tlen[w->trow] = w->tcol;
}

static void term_feed(Win *w, const char *buf, int n)
{
    int i;
    for (i = 0; i < n; i++) { /* NOSONAR */
        unsigned char c = (unsigned char)buf[i];
        if (w->tesc) {
            term_esc_feed(w, c);
            continue;
        }
        term_putc(w, c);
    }
    w->tdirty = 1;
}

void app_term_init(Win *w)
{
    char slave[128];
    int mfd;
    int pid;
    term_clear(w);
    w->tfd = -1;
    w->tpid = -1;
    mfd = pty_open(slave, (int)sizeof(slave));
    if (mfd < 0) {
        term_feed(w, "reunix-terminal: cannot open a pty\r\n", 36);
        return;
    }
    pid = fork();
    if (pid == 0) {
        int sfd;
        close(mfd);
        setsid();
        sfd = open(slave, O_RDWR);
        if (sfd < 0) _exit(126);
        dup2(sfd, 0);
        dup2(sfd, 1);
        dup2(sfd, 2);
        if (sfd > 2) close(sfd);
        execl("/bin/sh", "sh", (char *)0);
        _exit(127);
    }
    if (pid < 0) {
        close(mfd);
        term_feed(w, "reunix-terminal: fork failed\r\n", 30);
        return;
    }
    w->tfd = mfd;
    w->tpid = pid;
    fcntl(w->tfd, F_SETFL, O_NONBLOCK);
    {
        struct winsize ws;
        memset(&ws, 0, sizeof(ws));
        ws.ws_row = 30;
        ws.ws_col = 88;
        ioctl(w->tfd, TIOCSWINSZ, &ws);
    }
}

void app_term_close(Win *w)
{
    if (w->tfd >= 0) {
        close(w->tfd);
        w->tfd = -1;
    }
    if (w->tpid > 0) {
        kill((pid_t)w->tpid, SIGHUP);
        kill((pid_t)w->tpid, SIGTERM);
        w->tpid = -1;
    }
}

static void term_shell_exit(Win *w)
{
    term_feed(w, "\r\n[shell exited]\r\n", 17);
    close(w->tfd);
    w->tfd = -1;
}

static void term_poll_win(Win *w)
{
    for (;;) {
        char buf[1024];
        ssize_t n;
        int st;
        int wp;
        n = read(w->tfd, buf, sizeof(buf));
        if (n > 0) {
            term_feed(w, buf, (int)n);
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return;
        if (n < 0 && errno == EINTR) continue;
        if (n == 0) {
            if (w->tpid <= 0) return;
            wp = (int)waitpid((pid_t)w->tpid, &st, WNOHANG);
            if (wp != w->tpid) return;
            w->tpid = -1;
            term_shell_exit(w);
            return;
        }
        if (w->tpid > 0) {
            waitpid((pid_t)w->tpid, &st, WNOHANG);
            w->tpid = -1;
        }
        term_shell_exit(w);
        return;
    }
}

void app_term_poll(Desktop *dt)
{
    int i;
    for (i = 0; i < RD_MAX_WINS; i++) { /* NOSONAR */
        Win *w = &dt->wins[i];
        if (!w->used || !w->internal || w->app != RD_APP_TERM2 || w->tfd < 0) continue;
        term_poll_win(w);
        if (w->tdirty && !w->minimized) {
            w->tdirty = 0;
            app_term_draw(dt, i);
        }
    }
}

static void term_draw_rows(Desktop *dt, int idx, int maxrow, int rows)
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int top = 44;
    int line_h = 16;
    int start = maxrow - rows + 1;
    int i;
    if (start < 0) start = 0;
    for (i = 0; i < rows; i++) { /* NOSONAR */
        int li = start + i;
        int yy = top + i * line_h;
        if (li > maxrow) break;
        rd_text_draw_n(&w->cv, a, RD_FONT_MONO, 10, yy + 12, w->tlines[li], w->tlen[li], C_TEXT, 255);
        if (li == w->trow && w->tscroll == 0 && w->tcol > 0) {
            int cxp = 10 + rd_text_width_n(a, RD_FONT_MONO, w->tlines[li], w->tcol);
            cv_fill_rect(&w->cv, cxp, yy + 1, 8, line_h - 2, C_ACCENT);
        }
    }
}

void app_term_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int rows;
    int top = 44;
    int line_h = 16;
    int maxrow;
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(8, 11, 18));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_TERMINAL, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "Terminal - /bin/sh (AT&T Bourne shell)", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "pty  |  MODERN"), 27,
                 "pty  |  MODERN", C_MUTED, 255);
    rows = (w->ch - top - 8) / line_h;
    if (rows < 1) rows = 1;
    maxrow = w->trow;
    if (w->tscroll > 0) maxrow = w->trow - w->tscroll;
    if (maxrow >= 64) maxrow = 63;
    if (w->tscroll > 63) w->tscroll = 63;
    term_draw_rows(dt, idx, maxrow, rows);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "scroll: wheel"), w->ch - 8,
                 "scroll: wheel", C_DIM, 255);
    rd_present(a, w->client, &w->cv);
}

void app_term_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    (void)x;
    (void)y;
    if (button == Button4) {
        if (w->tscroll < 60) w->tscroll++;
        app_term_draw(dt, idx);
    } else if (button == Button5) {
        if (w->tscroll > 0) w->tscroll--;
        app_term_draw(dt, idx);
    }
}

void app_term_key(Desktop *dt, int idx, XKeyEvent *ev)
{
    Win *w = &dt->wins[idx];
    char buf[16];
    KeySym ks = 0;
    XComposeStatus cs;
    int n;
    if (w->tfd < 0) return;
    memset(&cs, 0, sizeof(cs));
    memset(buf, 0, sizeof(buf));
    n = XLookupString(ev, buf, 15, &ks, &cs);
    if (ks == XK_BackSpace) {
        char c = 127;
        (void)write(w->tfd, &c, 1);
        return;
    }
    if (ks == XK_Return || ks == XK_KP_Enter) {
        char c = '\n';
        (void)write(w->tfd, &c, 1);
        w->tscroll = 0;
        return;
    }
    if (ks == XK_Tab) {
        char c = '\t';
        (void)write(w->tfd, &c, 1);
        return;
    }
    if (ks == XK_Up) { const char *s = "\033[A"; (void)write(w->tfd, s, 3); return; }
    if (ks == XK_Down) { const char *s = "\033[B"; (void)write(w->tfd, s, 3); return; }
    if (ks == XK_Left) { const char *s = "\033[D"; (void)write(w->tfd, s, 3); return; }
    if (ks == XK_Right) { const char *s = "\033[C"; (void)write(w->tfd, s, 3); return; }
    if (n > 0) {
        int wr;
        if (ev->state & ControlMask) {
            char c = buf[0];
            wr = (int)write(w->tfd, &c, 1);
        } else {
            wr = (int)write(w->tfd, buf, (size_t)n);
        }
        (void)wr;
        w->tscroll = 0;
    }
}

/* ------------------------------------------------------------------ */
/* Image viewer (PPM P6 / P3)                                          */
/* ------------------------------------------------------------------ */

static int ppm_next_token(FILE *fp, char *out, int outsz)
{
    int c;
    int n = 0;
    for (;;) {
        c = fgetc(fp);
        if (c == EOF) return -1;
        if (c == '#') {
            while ((c = fgetc(fp)) != EOF && c != '\n') { }
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') continue;
        break;
    }
    while (c != EOF && c != ' ' && c != '\t' && c != '\n' && c != '\r' && c != '#') {
        if (n < outsz - 1) out[n++] = (char)c;
        c = fgetc(fp);
    }
    out[n] = 0;
    return n;
}

static int ppm_load(const char *path, unsigned char **rgb_out, int *w_out, int *h_out)
{
    FILE *fp;
    char tok[32];
    int w;
    int h;
    int maxv;
    int type;
    unsigned char *rgb;
    int i;
    fp = fopen(path, "rb");
    if (!fp) return -1;
    if (ppm_next_token(fp, tok, sizeof(tok)) < 0 || tok[0] != 'P') { fclose(fp); return -1; }
    type = tok[1] - '0';
    if (ppm_next_token(fp, tok, sizeof(tok)) < 0) { fclose(fp); return -1; }
    w = atoi(tok);
    if (ppm_next_token(fp, tok, sizeof(tok)) < 0) { fclose(fp); return -1; }
    h = atoi(tok);
    if (ppm_next_token(fp, tok, sizeof(tok)) < 0) { fclose(fp); return -1; }
    maxv = atoi(tok);
    if (w <= 0 || h <= 0 || w > 8000 || h > 8000 || maxv <= 0) { fclose(fp); return -1; }
    rgb = (unsigned char *)malloc((size_t)w * (size_t)h * 3);
    if (!rgb) { fclose(fp); return -1; }
    if (type == 6) {
        if (fread(rgb, 1, (size_t)w * (size_t)h * 3, fp) != (size_t)w * (size_t)h * 3) {
            free(rgb);
            fclose(fp);
            return -1;
        }
    } else if (type == 3) {
        for (i = 0; i < w * h * 3; i++) {
            if (ppm_next_token(fp, tok, sizeof(tok)) < 0) { free(rgb); fclose(fp); return -1; }
            rgb[i] = (unsigned char)(atoi(tok) * 255 / maxv);
        }
    } else {
        free(rgb);
        fclose(fp);
        return -1;
    }
    fclose(fp);
    *rgb_out = rgb;
    *w_out = w;
    *h_out = h;
    return 0;
}

static void img_scan(const Desktop *dt, Win *w)
{
    DIR *dp;
    const struct dirent *de;
    const char *dir = "/work/reunix/screenshots";
    w->img_count = 0;
    dp = opendir(dir);
    if (!dp) return;
    while ((de = readdir(dp)) != 0 && w->img_count < RD_MAX_IMG) {
        size_t l = strlen(de->d_name);
        if (l > 4 && strcmp(de->d_name + l - 4, ".ppm") == 0) {
            strncpy(w->img_names[w->img_count], de->d_name, 63);
            w->img_names[w->img_count][63] = 0;
            w->img_count++;
        }
    }
    closedir(dp);
    (void)dt;
}

static void img_reload(const Desktop *dt, Win *w)
{
    char path[400];
    if (w->img_rgb) {
        free(w->img_rgb);
        w->img_rgb = 0;
    }
    w->img_w = 0;
    w->img_h = 0;
    if (w->img_count <= 0) return;
    if (w->img_idx < 0) w->img_idx = 0;
    if (w->img_idx >= w->img_count) w->img_idx = w->img_count - 1;
    snprintf(path, sizeof(path), "/work/reunix/screenshots/%s", w->img_names[w->img_idx]);
    ppm_load(path, &w->img_rgb, &w->img_w, &w->img_h);
    (void)dt;
}

void app_img_init(Win *w)
{
    w->img_rgb = 0;
    w->img_w = 0;
    w->img_h = 0;
    w->img_idx = 0;
    w->img_count = 0;
    img_scan(0, w);
    img_reload(0, w);
}

static void img_draw_bitmap(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    int top = 92;
    int availw;
    int availh;
    int dw;
    int dh;
    int ox;
    int oy;
    int y;
    int x;
    if (!w->img_rgb || w->img_w <= 0 || w->img_h <= 0) return;
    availw = w->cw - 16;
    availh = w->ch - top - 30;
    if (availw < 10) availw = 10;
    if (availh < 10) availh = 10;
    dw = w->img_w;
    dh = w->img_h;
    if (dw > availw) {
        dh = dh * availw / dw;
        dw = availw;
    }
    if (dh > availh) {
        dw = dw * availh / dh;
        dh = availh;
    }
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;
    ox = (w->cw - dw) / 2;
    oy = top + (availh - dh) / 2;
    cv_shadow_round(&w->cv, ox - 6, oy - 6, dw + 12, dh + 12, 8, 8, 90);
    for (y = 0; y < dh; y++) { /* NOSONAR */
        int sy = y * w->img_h / dh;
        for (x = 0; x < dw; x++) { /* NOSONAR */
            int sx = x * w->img_w / dw;
            const unsigned char *p = w->img_rgb + ((size_t)sy * (size_t)w->img_w + (size_t)sx) * 3;
            rd_color col = RD_RGB(p[0], p[1], p[2]);
            cv_fill_rect(&w->cv, ox + x, oy + y, 1, 1, col);
        }
    }
}

void app_img_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    char buf[160];
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_IMG, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "Image Viewer", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "ReUnix Modern"), 27,
                 "ReUnix Modern", C_DIM, 255);
    cv_fill_rect(&w->cv, 0, 44, w->cw, 42, RD_RGB(18, 24, 37));
    cv_fill_rect(&w->cv, 0, 85, w->cw, 1, C_BORDER);
    cv_round_rect(&w->cv, 12, 51, 60, 28, 8, C_SURFACE2);
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, 42, 69, "Prev", C_TEXT, 255);
    cv_round_rect(&w->cv, 78, 51, 60, 28, 8, C_SURFACE2);
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, 108, 69, "Next", C_TEXT, 255);
    cv_round_rect(&w->cv, 144, 51, 74, 28, 8, RD_RGB(30, 64, 120));
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, 181, 69, "Reload", C_TEXT, 255);
    if (w->img_count > 0) {
        snprintf(buf, sizeof(buf), "%s  (%d/%d)  %dx%d", w->img_names[w->img_idx], w->img_idx + 1, w->img_count,
                 w->img_w, w->img_h);
        rd_text_draw(&w->cv, a, RD_FONT_SMALL, 232, 69, buf, C_MUTED, 255);
    } else {
        rd_text_draw(&w->cv, a, RD_FONT_SMALL, 232, 69, "no .ppm files in /work/reunix/screenshots (use the Screenshot tool)", C_MUTED, 255);
    }
    img_draw_bitmap(dt, idx);
    rd_present(a, w->client, &w->cv);
}

void app_img_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    (void)button;
    if (y < 44 || y > 86) return;
    if (x >= 12 && x <= 72) {
        w->img_idx--;
        if (w->img_idx < 0) w->img_idx = w->img_count > 0 ? w->img_count - 1 : 0;
        img_reload(dt, w);
    } else if (x >= 78 && x <= 138) {
        w->img_idx++;
        if (w->img_idx >= w->img_count) w->img_idx = 0;
        img_reload(dt, w);
    } else if (x >= 144 && x <= 218) {
        img_scan(dt, w);
        img_reload(dt, w);
    } else return;
    app_img_draw(dt, idx);
}

void app_img_key(Desktop *dt, int idx, XKeyEvent *ev)
{
    char buf[8];
    KeySym ks = 0;
    XComposeStatus cs;
    int n;
    memset(&cs, 0, sizeof(cs));
    n = XLookupString(ev, buf, 7, &ks, &cs);
    if (ks == XK_space || ks == XK_Right) {
        app_img_click(dt, idx, 100, 60, 1);
    } else if (ks == XK_Left || ks == XK_BackSpace) {
        app_img_click(dt, idx, 30, 60, 1);
    } else if (n > 0 && (buf[0] == 'r' || buf[0] == 'R')) {
        app_img_click(dt, idx, 180, 60, 1);
    }
}

/* ------------------------------------------------------------------ */
/* Disk usage analyzer                                                 */
/* ------------------------------------------------------------------ */

static void disk_scan(const Desktop *dt, Win *w)
{
    FILE *fp;
    char line[256];
    w->disk_n = 0;
    fp = popen("/usr/bin/df -k 2>/dev/null", "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp) != 0 && w->disk_n < RD_MAX_LINES) {
            size_t l = strlen(line);
            while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
            strncpy(w->disk_lines[w->disk_n], line, RD_PROC_LINE - 1);
            w->disk_lines[w->disk_n][RD_PROC_LINE - 1] = 0;
            w->disk_n++;
        }
        pclose(fp);
    }
    fp = popen("/usr/bin/du -sk /work /work/reunix /usr/local /usr/X 2>/dev/null", "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp) != 0 && w->disk_n < RD_MAX_LINES) {
            size_t l = strlen(line);
            while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
            if (w->disk_n < RD_MAX_LINES) {
                strncpy(w->disk_lines[w->disk_n], line, RD_PROC_LINE - 1);
                w->disk_lines[w->disk_n][RD_PROC_LINE - 1] = 0;
                w->disk_n++;
            }
        }
        pclose(fp);
    }
    (void)dt;
}

void app_disk_init(Win *w)
{
    w->disk_scroll = 0;
    w->disk_n = 0;
    disk_scan(0, w);
}

static rd_color pct_color(int pct)
{
    if (pct > 85) return C_RED;
    if (pct > 60) return C_YELLOW;
    return C_GREEN;
}

static int disk_pct(const char *line)
{
    const char *s = line;
    while (*s) {
        if (*s == '%') {
            const char *e = s;
            const char *b = s;
            int mult = 1;
            int pct = 0;
            while (b > line && b[-1] >= '0' && b[-1] <= '9') b--;
            while (e > b) {
                e--;
                pct += (*e - '0') * mult;
                mult *= 10;
            }
            return pct;
        }
        s++;
    }
    return 0;
}

static void disk_draw_row(Desktop *dt, int idx, int li, int yy)
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int pct;
    int barw;
    rd_text_draw_n(&w->cv, a, RD_FONT_MONO, 14, yy, w->disk_lines[li], w->cw - 28, C_TEXT, 255);
    pct = disk_pct(w->disk_lines[li]);
    if (pct <= 0) return;
    barw = (w->cw - 28) * pct / 100;
    cv_round_rect(&w->cv, 14, yy + 6, w->cw - 28, 8, 4, C_SURFACE2);
    if (barw > 4) cv_round_rect(&w->cv, 14, yy + 6, barw, 8, 4, pct_color(pct));
}

void app_disk_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int i;
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_DISK, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "Disk Usage", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "ReUnix Modern"), 27,
                 "ReUnix Modern", C_DIM, 255);
    for (i = 0; i < w->disk_n; i++) { /* NOSONAR */
        int li = i + w->disk_scroll;
        int yy;
        if (li >= w->disk_n) break;
        yy = 96 + i * 20;
        if (yy > w->ch - 36) break;
        if (i == 0) {
            rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, yy, w->disk_lines[li], C_ACCENT, 255);
            continue;
        }
        disk_draw_row(dt, idx, li, yy);
    }
    cv_fill_rect(&w->cv, 0, w->ch - 30, w->cw, 30, RD_RGB(11, 15, 23));
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, w->ch - 11, "df -k  |  du -sk  |  click to refresh  |  wheel scroll", C_MUTED, 255);
    rd_present(a, w->client, &w->cv);
}

void app_disk_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    (void)x;
    (void)y;
    if (button == Button4) {
        if (w->disk_scroll > 0) w->disk_scroll--;
    } else if (button == Button5) {
        w->disk_scroll++;
    } else {
        disk_scan(dt, w);
    }
    app_disk_draw(dt, idx);
}

/* ------------------------------------------------------------------ */
/* Archive manager (real AT&T tar / cpio / compress)                   */
/* ------------------------------------------------------------------ */

static void arch_scan(const Desktop *dt, Win *w)
{
    FILE *fp;
    char cmd[640];
    char line[256];
    w->arch_n = 0;
    w->arch_scroll = 0;
    if (!w->arch_path[0]) {
        strcpy(w->arch_state, "No archive selected");
        return;
    }
    if (strstr(w->arch_path, ".tar") != 0 && strstr(w->arch_path, ".Z") != 0) {
        snprintf(cmd, sizeof(cmd), "/usr/bin/compress -dc %s 2>/dev/null | /bin/tar tvf - 2>&1", w->arch_path);
    } else if (strstr(w->arch_path, ".tar") != 0) {
        snprintf(cmd, sizeof(cmd), "/bin/tar tvf %s 2>&1", w->arch_path);
    } else if (strstr(w->arch_path, ".cpio") != 0) {
        snprintf(cmd, sizeof(cmd), "/usr/bin/cpio -icvt < %s 2>&1", w->arch_path);
    } else if (strstr(w->arch_path, ".Z") != 0) {
        snprintf(cmd, sizeof(cmd), "/usr/bin/compress -dc %s 2>&1", w->arch_path);
    } else {
        strcpy(w->arch_state, "unknown archive format (.tar / .tar.Z / .Z / .cpio)");
        return;
    }
    fp = popen(cmd, "r");
    if (!fp) {
        strcpy(w->arch_state, "cannot run archive tool");
        return;
    }
    while (fgets(line, sizeof(line), fp) != 0 && w->arch_n < RD_MAX_LINES) {
        size_t l = strlen(line);
        while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
        strncpy(w->arch_lines[w->arch_n], line, RD_PROC_LINE - 1);
        w->arch_lines[w->arch_n][RD_PROC_LINE - 1] = 0;
        w->arch_n++;
    }
    pclose(fp);
    snprintf(w->arch_state, sizeof(w->arch_state), "%d entries  |  %s", w->arch_n, w->arch_path);
    (void)dt;
}

void app_arch_init(Win *w)
{
    w->arch_n = 0;
    w->arch_scroll = 0;
    w->arch_state[0] = 0;
    if (w->arch_path[0] == 0) {
        strcpy(w->arch_path, "/work/reunix/reunix-archive.tar");
    }
}

void app_arch_refresh(Desktop *dt, int idx)
{
    arch_scan(dt, &dt->wins[idx]);
    app_arch_draw(dt, idx);
}

void app_arch_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int i;
    int visible;
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_FOLDER, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "Archive Manager", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "tar / cpio / compress"), 27,
                 "tar / cpio / compress", C_DIM, 255);
    cv_fill_rect(&w->cv, 0, 44, w->cw, 42, RD_RGB(18, 24, 37));
    cv_fill_rect(&w->cv, 0, 85, w->cw, 1, C_BORDER);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, 70, w->arch_path[0] ? w->arch_path : "(no archive)", C_TEXT, 255);
    cv_round_rect(&w->cv, w->cw - 210, 52, 92, 26, 8, C_SURFACE2);
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, w->cw - 164, 70, "List", C_TEXT, 255);
    cv_round_rect(&w->cv, w->cw - 110, 52, 96, 26, 8, RD_RGB(30, 64, 120));
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, w->cw - 62, 70, "Extract", C_TEXT, 255);
    visible = (w->ch - 92 - 30) / 16;
    if (visible < 1) visible = 1;
    for (i = 0; i < visible; i++) { /* NOSONAR */
        int li = w->arch_scroll + i;
        int yy = 92 + i * 16;
        if (li >= w->arch_n) break;
        rd_text_draw_n(&w->cv, a, RD_FONT_MONO, 14, yy + 12, w->arch_lines[li], w->cw - 28, C_TEXT, 255);
    }
    if (w->arch_n == 0) {
        rd_text_draw(&w->cv, a, RD_FONT_UI, 14, 112, w->arch_state[0] ? w->arch_state : "No archive loaded", C_MUTED, 255);
    }
    cv_fill_rect(&w->cv, 0, w->ch - 30, w->cw, 30, RD_RGB(11, 15, 23));
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, w->ch - 11, w->arch_state, C_MUTED, 255);
    rd_present(a, w->client, &w->cv);
}

void app_arch_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    (void)button;
    if (y >= 52 && y <= 78) {
        if (x >= w->cw - 210 && x <= w->cw - 118) {
            arch_scan(dt, w);
            app_arch_draw(dt, idx);
            return;
        }
        if (x >= w->cw - 110 && x <= w->cw - 14) {
            char cmd[700];
            mkdir("/work/reunix/extracted", 0700);
            if (strstr(w->arch_path, ".tar.Z") != 0) {
                snprintf(cmd, sizeof(cmd), "cd /work/reunix/extracted && /usr/bin/compress -dc %s | /bin/tar xvf - 2>&1", w->arch_path);
            } else if (strstr(w->arch_path, ".tar") != 0) {
                snprintf(cmd, sizeof(cmd), "cd /work/reunix/extracted && /bin/tar xvf %s 2>&1", w->arch_path);
            } else if (strstr(w->arch_path, ".cpio") != 0) {
                snprintf(cmd, sizeof(cmd), "cd /work/reunix/extracted && /usr/bin/cpio -icduv < %s 2>&1", w->arch_path);
            } else {
                strcpy(w->arch_state, "cannot extract this format");
                app_arch_draw(dt, idx);
                return;
            }
            {
                FILE *fp = popen(cmd, "r");
                if (fp) {
                    char line[256];
                    int cnt = 0;
                    while (fgets(line, sizeof(line), fp) != 0) cnt++;
                    pclose(fp);
                    snprintf(w->arch_state, sizeof(w->arch_state), "extracted %d entries to /work/reunix/extracted", cnt);
                }
            }
            rd_notify(dt, "Archive extracted to /work/reunix/extracted");
            app_arch_draw(dt, idx);
            return;
        }
    }
    if (y > 92) {
        if (button == Button4) { if (w->arch_scroll > 0) w->arch_scroll--; }
        else if (button == Button5) { w->arch_scroll++; }
        app_arch_draw(dt, idx);
    }
}

void app_arch_key(Desktop *dt, int idx, XKeyEvent *ev)
{
    Win *w = &dt->wins[idx];
    char buf[64];
    KeySym ks = 0;
    XComposeStatus cs;
    int n;
    memset(&cs, 0, sizeof(cs));
    memset(buf, 0, sizeof(buf));
    n = XLookupString(ev, buf, 63, &ks, &cs);
    if (ks == XK_Return) {
        arch_scan(dt, w);
        app_arch_draw(dt, idx);
        return;
    }
    if (ks == XK_BackSpace) {
        size_t l = strlen(w->arch_path);
        if (l > 0) w->arch_path[l - 1] = 0;
        app_arch_draw(dt, idx);
        return;
    }
    if (n > 0 && buf[0] >= 32 && buf[0] < 127) {
        size_t l = strlen(w->arch_path);
        if (l + n < sizeof(w->arch_path) - 1) {
            memcpy(w->arch_path + l, buf, (size_t)n);
            w->arch_path[l + n] = 0;
        }
        app_arch_draw(dt, idx);
    }
}

/* ------------------------------------------------------------------ */
/* Settings: wallpaper, accent, font and display information           */
/* ------------------------------------------------------------------ */

void app_settings_init(Win *w)
{
    (void)w;
}

static const char *theme_names[3] = { "Blue Nebula", "Graphite", "Amber Dusk" };
static const char *accent_names[3] = { "Sky Blue", "Emerald", "Amber" };

void app_settings_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int i;
    char buf[96];
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_SETTINGS, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "Settings", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "ReUnix Desktop 1.0 Preview"), 27,
                 "ReUnix Desktop 1.0 Preview", C_DIM, 255);

    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 22, 78, "WALLPAPER", C_DIM, 255);
    for (i = 0; i < 3; i++) { /* NOSONAR */
        int bx = 22 + i * 150;
        if (dt->theme == i) {
            cv_round_rect(&w->cv, bx, 90, 140, 34, 10, C_ACCENT2);
            cv_round_rect_border(&w->cv, bx, 90, 140, 34, 10, C_TEXT, 200, 1);
        } else {
            cv_round_rect(&w->cv, bx, 90, 140, 34, 10, C_SURFACE2);
        }
        rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, bx + 70, 112, theme_names[i], C_TEXT, 255);
    }
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 22, 168, "ACCENT COLOUR", C_DIM, 255);
    for (i = 0; i < 3; i++) { /* NOSONAR */
        int bx = 22 + i * 150;
        if (dt->accent == i) {
            cv_round_rect(&w->cv, bx, 180, 140, 34, 10, C_ACCENT2);
            cv_round_rect_border(&w->cv, bx, 180, 140, 34, 10, C_TEXT, 200, 1);
        } else {
            cv_round_rect(&w->cv, bx, 180, 140, 34, 10, C_SURFACE2);
        }
        rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, bx + 70, 202, accent_names[i], C_TEXT, 255);
    }
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 22, 254, "FONTS", C_DIM, 255);
    rd_text_draw(&w->cv, a, RD_FONT_UI, 22, 274, "Helvetica + Courier Type 1 (USL X11R5), anti-aliased by FreeType 2.1.10", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 22, 316, "DISPLAY MODE", C_DIM, 255);
    snprintf(buf, sizeof(buf), "%d x %d  |  8-bit PseudoColor  |  USL XWIN WGS X11R5  |  SHAPE only", dt->W, dt->H);
    rd_text_draw(&w->cv, a, RD_FONT_UI, 22, 336, buf, C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 22, 360, "The AT&T X11R5 server has a fixed 1280x1024 PseudoColor screen (no RandR/XRender).", C_MUTED, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 22, 402, "Changes apply immediately and are saved to /work/reunix/desktop.conf.", C_MUTED, 255);
    rd_present(a, w->client, &w->cv);
}

void app_settings_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    int i;
    (void)button;
    if (y >= 90 && y <= 124) {
        for (i = 0; i < 3; i++) {
            if (x >= 22 + i * 150 && x <= 22 + i * 150 + 140) {
                dt->theme = i;
                rd_settings_save(dt);
                rd_redraw_desktop(dt);
                rd_draw_panel(dt);
                rd_draw_dock(dt);
                app_settings_draw(dt, idx);
                return;
            }
        }
    }
    if (y >= 180 && y <= 214) {
        for (i = 0; i < 3; i++) {
            if (x >= 22 + i * 150 && x <= 22 + i * 150 + 140) {
                dt->accent = i;
                rd_settings_save(dt);
                rd_redraw_desktop(dt);
                rd_draw_panel(dt);
                rd_draw_dock(dt);
                app_settings_draw(dt, idx);
                return;
            }
        }
    }
    (void)w;
}

/* ------------------------------------------------------------------ */
/* ReUnix package manager (repo manifest, install/remove/verify/rollback) */
/* ------------------------------------------------------------------ */

#define PKG_ROOT "/work/reunix/pkg"
#define PKG_REPO "/work/reunix/repo"

static unsigned long fnv1a(const unsigned char *p, size_t n)
{
    unsigned long h = 2166136261UL;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= (unsigned long)p[i];
        h *= 16777619UL;
    }
    return h;
}

static unsigned long fnv1a_file(const char *path)
{
    FILE *fp;
    unsigned long h = 2166136261UL;
    unsigned char buf[4096];
    size_t n;
    fp = fopen(path, "rb");
    if (!fp) return 0;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        size_t i;
        for (i = 0; i < n; i++) { /* NOSONAR */
            h ^= (unsigned long)buf[i];
            h *= 16777619UL;
        }
    }
    fclose(fp);
    return h;
}

static int copy_file(const char *src, const char *dst)
{
    FILE *in;
    FILE *out;
    unsigned char buf[4096];
    size_t n;
    in = fopen(src, "rb");
    if (!in) return -1;
    out = fopen(dst, "wb");
    if (!out) { fclose(in); return -1; }
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) { fclose(in); fclose(out); return -1; }
    }
    fclose(in);
    fclose(out);
    return 0;
}

static void pkg_mkdirs(const char *path)
{
    char buf[512];
    char *p;
    strncpy(buf, path, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    for (p = buf + 1; *p; p++) {
        if (*p == '/') {
            *p = 0;
            mkdir(buf, 0700);
            *p = '/';
        }
    }
    mkdir(buf, 0700);
}

static void pkg_latest_version(const char *name, char *latest, int lsz)
{
    char vpath[512];
    char mpath[512];
    DIR *vd;
    const struct dirent *vde;
    FILE *fp;
    latest[0] = 0;
    snprintf(vpath, sizeof(vpath), PKG_REPO "/%s", name);
    vd = opendir(vpath);
    if (!vd) return;
    while ((vde = readdir(vd)) != 0) {
        if (vde->d_name[0] == '.') continue;
        snprintf(mpath, sizeof(mpath), PKG_REPO "/%s/%s/MANIFEST", name, vde->d_name);
        fp = fopen(mpath, "r");
        if (!fp) continue;
        fclose(fp);
        if (strcmp(vde->d_name, latest) > 0) {
            strncpy(latest, vde->d_name, (size_t)lsz - 1);
            latest[lsz - 1] = 0;
        }
    }
    closedir(vd);
}

static void pkg_installed_state(const char *name, char *state, int ssz)
{
    char inst[400];
    FILE *fp;
    state[0] = 0;
    snprintf(inst, sizeof(inst), PKG_ROOT "/%s.installed", name);
    fp = fopen(inst, "r");
    if (!fp) return;
    if (fgets(state, ssz, fp)) {
        size_t l = strlen(state);
        while (l > 0 && (state[l - 1] == '\n' || state[l - 1] == '\r')) state[--l] = 0;
    }
    fclose(fp);
}

static void pkg_add_line(Win *w, const char *name)
{
    char latest[64];
    char state[64];
    pkg_latest_version(name, latest, (int)sizeof(latest));
    if (!latest[0]) return;
    pkg_installed_state(name, state, (int)sizeof(state));
    if (state[0])
        snprintf(w->pkg_lines[w->pkg_n], RD_PROC_LINE, "%s  latest %s  installed %s", name, latest, state);
    else
        snprintf(w->pkg_lines[w->pkg_n], RD_PROC_LINE, "%s  latest %s  not installed", name, latest);
    w->pkg_n++;
}

static void pkg_scan(const Desktop *dt, Win *w)
{
    DIR *dp;
    const struct dirent *de;
    w->pkg_n = 0;
    w->pkg_scroll = 0;
    dp = opendir(PKG_REPO);
    if (!dp) {
        strcpy(w->pkg_state, "repository /work/reunix/repo not found");
        return;
    }
    while ((de = readdir(dp)) != 0 && w->pkg_n < RD_MAX_LINES) {
        if (de->d_name[0] == '.') continue;
        pkg_add_line(w, de->d_name);
    }
    closedir(dp);
    snprintf(w->pkg_state, sizeof(w->pkg_state), "%d packages in repo  |  state in /work/reunix/pkg  |  offline install", w->pkg_n);
    (void)dt;
}

static int pkg_manifest_read(const char *pkg, const char *ver, char files[][96], unsigned long *hash, int max)
{
    char path[512];
    FILE *fp;
    int n = 0;
    snprintf(path, sizeof(path), PKG_REPO "/%s/%s/MANIFEST", pkg, ver);
    fp = fopen(path, "r");
    if (!fp) return -1;
    while (n < max) {
        char line[256];
        char fname[96];
        unsigned long h;
        if (!fgets(line, sizeof(line), fp)) break;
        if (sscanf(line, "file %95s %lx", fname, &h) == 2) {
            strncpy(files[n], fname, 95);
            files[n][95] = 0;
            hash[n] = h;
            n++;
        }
    }
    fclose(fp);
    return n;
}

static int pkg_install_file(Win *w, const char *pkg, const char *ver, const char *fname, unsigned long expect)
{
    char src[512];
    char dst[512];
    char dir[512];
    char *sl;
    size_t l;
    snprintf(src, sizeof(src), PKG_REPO "/%s/%s/%s", pkg, ver, fname);
    if (fnv1a_file(src) != expect) {
        snprintf(w->pkg_state, sizeof(w->pkg_state), "integrity check failed: %s", fname);
        return -1;
    }
    snprintf(dst, sizeof(dst), "%s/%s/%s", PKG_ROOT, pkg, fname);
    sl = strrchr(dst, '/');
    if (sl) {
        l = (size_t)(sl - dst);
        if (l >= sizeof(dir)) l = sizeof(dir) - 1;
        memcpy(dir, dst, l);
        dir[l] = 0;
        pkg_mkdirs(dir);
    }
    if (copy_file(src, dst) != 0) {
        snprintf(w->pkg_state, sizeof(w->pkg_state), "copy failed: %s", fname);
        return -1;
    }
    return 0;
}

static void pkg_mark_installed(const char *pkg, const char *ver)
{
    char st[512];
    FILE *fp;
    snprintf(st, sizeof(st), PKG_ROOT "/%s.installed", pkg);
    pkg_mkdirs(PKG_ROOT);
    fp = fopen(st, "w");
    if (fp) {
        fprintf(fp, "%s\n", ver);
        fclose(fp);
    }
}

static int pkg_install(Desktop *dt, Win *w, const char *pkg, const char *ver)
{
    char files[32][96];
    unsigned long hash[32];
    int n;
    int i;
    int ok = 0;
    (void)dt;
    n = pkg_manifest_read(pkg, ver, files, hash, 32);
    if (n <= 0) {
        snprintf(w->pkg_state, sizeof(w->pkg_state), "manifest missing for %s/%s", pkg, ver);
        return -1;
    }
    for (i = 0; i < n; i++) { /* NOSONAR */
        if (pkg_install_file(w, pkg, ver, files[i], hash[i]) != 0) return -1;
        ok++;
    }
    pkg_mark_installed(pkg, ver);
    snprintf(w->pkg_state, sizeof(w->pkg_state), "installed %s %s (%d files)", pkg, ver, ok);
    return 0;
}

static void pkg_remove(Desktop *dt, Win *w, const char *pkg)
{
    char st[512];
    char ver[64];
    char files[32][96];
    unsigned long hash[32];
    int n;
    int i;
    FILE *fp;
    ver[0] = 0;
    snprintf(st, sizeof(st), PKG_ROOT "/%s.installed", pkg);
    fp = fopen(st, "r");
    if (!fp) {
        snprintf(w->pkg_state, sizeof(w->pkg_state), "%s is not installed", pkg);
        return;
    }
    if (fgets(ver, sizeof(ver), fp)) {
        size_t l = strlen(ver);
        while (l > 0 && (ver[l - 1] == '\n' || ver[l - 1] == '\r')) ver[--l] = 0;
    }
    fclose(fp);
    n = pkg_manifest_read(pkg, ver, files, hash, 32);
    for (i = 0; i < n; i++) { /* NOSONAR */
        char dst[512];
        snprintf(dst, sizeof(dst), "%s/%s/%s", PKG_ROOT, pkg, files[i]);
        unlink(dst);
    }
    unlink(st);
    snprintf(w->pkg_state, sizeof(w->pkg_state), "removed %s %s", pkg, ver);
    (void)dt;
}

static void pkg_verify(Desktop *dt, Win *w, const char *pkg)
{
    char st[512];
    char ver[64];
    char files[32][96];
    unsigned long hash[32];
    int n;
    int i;
    int bad = 0;
    FILE *fp;
    ver[0] = 0;
    snprintf(st, sizeof(st), PKG_ROOT "/%s.installed", pkg);
    fp = fopen(st, "r");
    if (!fp) {
        snprintf(w->pkg_state, sizeof(w->pkg_state), "%s is not installed", pkg);
        return;
    }
    if (fgets(ver, sizeof(ver), fp)) {
        size_t l = strlen(ver);
        while (l > 0 && (ver[l - 1] == '\n' || ver[l - 1] == '\r')) ver[--l] = 0;
    }
    fclose(fp);
    n = pkg_manifest_read(pkg, ver, files, hash, 32);
    for (i = 0; i < n; i++) { /* NOSONAR */
        char dst[512];
        unsigned long h;
        snprintf(dst, sizeof(dst), "%s/%s/%s", PKG_ROOT, pkg, files[i]);
        h = fnv1a_file(dst);
        if (h != hash[i]) bad++;
    }
    if (bad == 0) snprintf(w->pkg_state, sizeof(w->pkg_state), "verified %s %s: %d files OK (FNV-1a)", pkg, ver, n);
    else snprintf(w->pkg_state, sizeof(w->pkg_state), "verify %s %s: %d files corrupted", pkg, ver, bad);
    (void)dt;
}

static void pkg_rollback(Desktop *dt, Win *w, const char *pkg)
{
    char path[512];
    char line[256];
    char first[96];
    int count = 0;
    FILE *fp;
    first[0] = 0;
    snprintf(path, sizeof(path), PKG_REPO "/%s/VERSIONS", pkg);
    fp = fopen(path, "r");
    if (!fp) {
        snprintf(w->pkg_state, sizeof(w->pkg_state), "no VERSIONS list for %s", pkg);
        return;
    }
    while (fgets(line, sizeof(line), fp)) {
        size_t l = strlen(line);
        while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
        if (!line[0]) continue;
        if (count == 0) {
            strncpy(first, line, 95);
            first[95] = 0;
        }
        count++;
    }
    fclose(fp);
    if (count < 2) {
        snprintf(w->pkg_state, sizeof(w->pkg_state), "no earlier version to roll back to for %s", pkg);
        return;
    }
    pkg_install(dt, w, pkg, first);
    snprintf(w->pkg_state, sizeof(w->pkg_state), "rolled back %s to %s", pkg, first);
}

void app_pkg_init(Win *w)
{
    w->pkg_sel = 0;
    w->pkg_n = 0;
    w->pkg_scroll = 0;
    w->pkg_state[0] = 0;
    pkg_scan(0, w);
}

static void pkg_name_of(const Win *w, int idx, char *out, int outsz)
{
    const char *s = w->pkg_lines[idx];
    int n = 0;
    while (*s == ' ' || *s == '\t') s++;
    out[0] = 0;
    while (s[n] && s[n] != ' ' && n < outsz - 1) {
        out[n] = s[n];
        n++;
    }
    out[n] = 0;
}

void app_pkg_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int i;
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_PKG, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "Package Manager", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "offline repo /work/reunix/repo"), 27,
                 "offline repo /work/reunix/repo", C_DIM, 255);
    cv_fill_rect(&w->cv, 0, 44, w->cw, 42, RD_RGB(18, 24, 37));
    cv_fill_rect(&w->cv, 0, 85, w->cw, 1, C_BORDER);
    cv_round_rect(&w->cv, 14, 52, 76, 26, 8, RD_RGB(30, 64, 120));
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, 52, 69, "Install", C_TEXT, 255);
    cv_round_rect(&w->cv, 96, 52, 76, 26, 8, C_SURFACE2);
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, 134, 69, "Remove", C_TEXT, 255);
    cv_round_rect(&w->cv, 178, 52, 76, 26, 8, C_SURFACE2);
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, 216, 69, "Verify", C_TEXT, 255);
    cv_round_rect(&w->cv, 260, 52, 92, 26, 8, C_SURFACE2);
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, 306, 69, "Rollback", C_TEXT, 255);
    cv_round_rect(&w->cv, 358, 52, 76, 26, 8, C_SURFACE2);
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, 396, 69, "Refresh", C_TEXT, 255);
    for (i = 0; i < w->pkg_n; i++) { /* NOSONAR */
        int yy = 96 + i * 24;
        if (yy > w->ch - 44) break;
        if (i == w->pkg_sel) cv_round_rect_alpha(&w->cv, 10, yy - 4, w->cw - 22, 22, 6, C_ACCENT2, 90);
        rd_text_draw(&w->cv, a, RD_FONT_MONO, 16, yy + 12, w->pkg_lines[i], C_TEXT, 255);
    }
    if (w->pkg_n == 0) {
        rd_text_draw(&w->cv, a, RD_FONT_UI, 16, 112, "No packages. Add a repo under /work/reunix/repo/<name>/<version>/MANIFEST", C_MUTED, 255);
    }
    cv_fill_rect(&w->cv, 0, w->ch - 30, w->cw, 30, RD_RGB(11, 15, 23));
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, w->ch - 11, w->pkg_state, C_MUTED, 255);
    rd_present(a, w->client, &w->cv);
}

static void pkg_refresh_keep(Desktop *dt, Win *w, const char *keep)
{
    pkg_scan(dt, w);
    if (keep[0]) {
        strncpy(w->pkg_state, keep, sizeof(w->pkg_state) - 1);
        w->pkg_state[sizeof(w->pkg_state) - 1] = 0;
    }
}

static void pkg_keep_state(char *keep, size_t ksz, const Win *w)
{
    strncpy(keep, w->pkg_state, ksz - 1);
    keep[ksz - 1] = 0;
}

static void pkg_click_install(Desktop *dt, Win *w, const char *pkg)
{
    char vpath[512];
    char ver[64];
    char keep[160];
    DIR *dp;
    const struct dirent *de;
    keep[0] = 0;
    ver[0] = 0;
    snprintf(vpath, sizeof(vpath), PKG_REPO "/%s", pkg);
    dp = opendir(vpath);
    if (dp) {
        while ((de = readdir(dp)) != 0) {
            char mp[600];
            FILE *mf;
            if (de->d_name[0] == '.') continue;
            snprintf(mp, sizeof(mp), PKG_REPO "/%s/%s/MANIFEST", pkg, de->d_name);
            mf = fopen(mp, "r");
            if (!mf) continue;
            fclose(mf);
            if (!ver[0] || strcmp(de->d_name, ver) > 0) {
                strncpy(ver, de->d_name, sizeof(ver) - 1);
                ver[sizeof(ver) - 1] = 0;
            }
        }
        closedir(dp);
    }
    if (!ver[0]) snprintf(w->pkg_state, sizeof(w->pkg_state), "no version dir under %s (pkg=%s)", vpath, pkg);
    if (ver[0]) pkg_install(dt, w, pkg, ver);
    pkg_keep_state(keep, sizeof(keep), w);
    pkg_refresh_keep(dt, w, keep);
}

static void pkg_click_remove(Desktop *dt, Win *w, const char *pkg)
{
    char keep[160];
    pkg_remove(dt, w, pkg);
    pkg_keep_state(keep, sizeof(keep), w);
    pkg_refresh_keep(dt, w, keep);
}

static void pkg_click_rollback(Desktop *dt, Win *w, const char *pkg)
{
    char keep[160];
    pkg_rollback(dt, w, pkg);
    pkg_keep_state(keep, sizeof(keep), w);
    pkg_refresh_keep(dt, w, keep);
}

void app_pkg_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    char pkg[64];
    (void)button;
    if (y >= 96 && y < 96 + w->pkg_n * 24) {
        int row = (y - 96) / 24;
        if (row >= 0 && row < w->pkg_n) {
            w->pkg_sel = row;
            app_pkg_draw(dt, idx);
        }
        return;
    }
    if (y < 52 || y > 78) return;
    if (w->pkg_n <= 0) return;
    pkg_name_of(w, w->pkg_sel, pkg, (int)sizeof(pkg));
    if (x >= 14 && x <= 90) pkg_click_install(dt, w, pkg);
    else if (x >= 96 && x <= 172) pkg_click_remove(dt, w, pkg);
    else if (x >= 178 && x <= 254) pkg_verify(dt, w, pkg);
    else if (x >= 260 && x <= 352) pkg_click_rollback(dt, w, pkg);
    else if (x >= 358 && x <= 434) pkg_scan(dt, w);
    else return;
    app_pkg_draw(dt, idx);
}

/* ------------------------------------------------------------------ */
/* Application menu editor                                             */
/* ------------------------------------------------------------------ */

void app_menu_ed_init(Win *w)
{
    w->me_sel = 0;
}

void app_menu_ed_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int i;
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_MENU, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "Application Menu Editor", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "click to show / hide"), 27,
                 "click to show / hide", C_DIM, 255);
    for (i = 0; i < RD_NUM_ACTIONS; i++) { /* NOSONAR */
        int yy = 56 + i * 32;
        int hidden = dt->menu_hidden[i];
        int bw;
        if (yy > w->ch - 40) break;
        if (!hidden) {
            cv_round_rect(&w->cv, 14, yy, w->cw - 28, 26, 8, C_SURFACE2);
            cv_round_rect_border(&w->cv, 14, yy, w->cw - 28, 26, 8, C_BORDER, 200, 1);
        } else {
            cv_round_rect_alpha(&w->cv, 14, yy, w->cw - 28, 26, 8, C_SURFACE, 120);
        }
        cv_draw_icon(&w->cv, rd_menu_icon(i), 22, yy + 4, 18);
        rd_text_draw(&w->cv, a, RD_FONT_BOLD, 50, yy + 17, rd_menu_title(i), hidden ? C_DIM : C_TEXT, 255);
        bw = rd_text_width(a, RD_FONT_SMALL, rd_menu_badge(i)) + 14;
        cv_round_rect_alpha(&w->cv, w->cw - 96 - bw, yy + 4, bw, 18, 9, hidden ? RD_RGB(48, 56, 72) : RD_RGB(30, 64, 120), 255);
        rd_text_draw_center(&w->cv, a, RD_FONT_SMALL, w->cw - 96 - bw / 2, yy + 17, rd_menu_badge(i), C_TEXT, 255);
        rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 22 - rd_text_width(a, RD_FONT_SMALL, hidden ? "HIDDEN" : "SHOWN"), yy + 17,
                     hidden ? "HIDDEN" : "SHOWN", hidden ? C_RED : C_GREEN, 255);
    }
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, w->ch - 12, "Saved to /work/reunix/menu.conf  |  the Applications menu and launchers update live", C_MUTED, 255);
    rd_present(a, w->client, &w->cv);
}

void app_menu_ed_click(Desktop *dt, int idx, int x, int y, int button)
{
    int i;
    (void)x;
    (void)button;
    if (y < 56) return;
    i = (y - 56) / 32;
    if (i < 0 || i >= RD_NUM_ACTIONS) return;
    dt->menu_hidden[i] = !dt->menu_hidden[i];
    rd_menu_save(dt);
    if (dt->menu_open) rd_draw_menu(dt);
    app_menu_ed_draw(dt, idx);
}
