/* ReUnix project code; not part of original Research Unix V7 or AT&T System V sources. */
/* rd_apps.c - built-in modern applications: Files, Editor, System Info. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <dirent.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "rd_ui.h"

static const char *places_name[4] = { "Home", "ReUnix", "System", "Root" };
static const char *places_path[4] = { "/work", "/work/reunix", "/usr", "/" };

static void join_path(char *out, int outsz, const char *dir, const char *name)
{
    size_t pos = 0;
    size_t i;
    if (outsz <= 0) return;
    for (i = 0; pos + 1 < (size_t)outsz && dir[i]; i++) out[pos++] = dir[i];
    if ((pos == 0 || out[pos - 1] != '/') && pos + 1 < (size_t)outsz) out[pos++] = '/';
    for (i = 0; pos + 1 < (size_t)outsz && name[i]; i++) out[pos++] = name[i];
    out[pos] = 0;
}

static int files_scan(const char *cwd, RD_DirEnt *list, int max, const char *filter)
{
    DIR *dp;
    const struct dirent *de;
    int n = 0;
    int i;
    int j;
    dp = opendir(cwd);
    if (!dp) return 0;
    while ((de = readdir(dp)) != 0 && n < max) {
        struct stat st;
        char path[1024];
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (filter && filter[0] && strstr(de->d_name, filter) == 0) continue;
        join_path(path, (int)sizeof(path), cwd, de->d_name);
        if (stat(path, &st) != 0) continue;
        strncpy(list[n].name, de->d_name, sizeof(list[n].name) - 1);
        list[n].name[sizeof(list[n].name) - 1] = 0;
        list[n].isdir = S_ISDIR(st.st_mode) ? 1 : 0;
        list[n].size = (long)st.st_size;
        list[n].mtime = (long)st.st_mtime;
        n++;
    }
    closedir(dp);
    for (i = 1; i < n; i++) { /* NOSONAR */
        RD_DirEnt tmp = list[i];
        j = i - 1;
        while (j >= 0) {
            int before;
            if (list[j].isdir != tmp.isdir) before = list[j].isdir < tmp.isdir;
            else before = strcmp(list[j].name, tmp.name) > 0;
            if (!before) break;
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = tmp;
    }
    return n;
}

void app_files_init(Win *w)
{
    w->sel = -1;
    w->last_sel = -1;
    w->last_click_ms = 0;
    w->scroll = 0;
    if (access("/work/reunix", R_OK) == 0) strcpy(w->cwd, "/work/reunix");
    else if (access("/work", R_OK) == 0) strcpy(w->cwd, "/work");
    else strcpy(w->cwd, "/");
}

static int place_icon(int idx)
{
    if (idx == 0) return ICON_HOME;
    if (idx == 1) return ICON_FILES;
    if (idx == 2) return ICON_FOLDER;
    return ICON_FILE;
}

void app_files_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    RD_DirEnt list[RD_MAX_FILES];
    int n;
    int i;
    int rows;
    int side_h;
    char str[64];
    int y0 = 54;
    int row_h = 32;
    int status_h = 26;
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));

    /* sidebar */
    cv_fill_rect_grad(&w->cv, 0, 0, 150, w->ch, RD_RGB(20, 27, 40), RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 149, 0, 1, w->ch, C_BORDER);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 16, 30, "PLACES", C_DIM, 255);
    for (i = 0; i < 4; i++) { /* NOSONAR */
        int py = 44 + i * 38;
        int active = strcmp(w->cwd, places_path[i]) == 0;
        if (active) cv_round_rect_alpha(&w->cv, 8, py, 134, 32, 8, C_ACCENT2, 70);
        cv_draw_icon(&w->cv, place_icon(i), 16, py + 6, 20);
        rd_text_draw(&w->cv, a, active ? RD_FONT_BOLD : RD_FONT_UI, 44, py + 21, places_name[i],
                     active ? C_TEXT : C_MUTED, 255);
    }
    side_h = 44 + 4 * 38 + 20;
    cv_round_rect_alpha(&w->cv, 12, side_h, 126, 1, 0, C_BORDER, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 16, side_h + 24, "ReUnix Desktop", C_DIM, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 16, side_h + 42, "1.0 Preview  |  Modern", C_DIM, 255);

    /* toolbar */
    cv_fill_rect(&w->cv, 150, 0, w->cw - 150, 48, RD_RGB(18, 24, 37));
    cv_fill_rect(&w->cv, 150, 47, w->cw - 150, 1, C_BORDER);
    cv_round_rect(&w->cv, 164, 10, 62, 28, 8, C_SURFACE2);
    cv_round_rect_border(&w->cv, 164, 10, 62, 28, 8, C_BORDER, 255, 1);
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, 195, 29, "Up", C_TEXT, 255);
    {
        int maxw = w->cw - 240 - 80;
        char path[512];
        int plen;
        strncpy(path, w->cwd, sizeof(path) - 1);
        path[sizeof(path) - 1] = 0;
        plen = (int)strlen(path);
        if (plen > 52) {
            path[0] = '.'; path[1] = '.'; path[2] = '.';
            strcpy(path + 3, w->cwd + plen - 48);
        }
        (void)maxw;
        rd_text_draw(&w->cv, a, RD_FONT_BOLD, 240, 29, path, C_TEXT, 255);
    }

    n = files_scan(w->cwd, list, RD_MAX_FILES, w->fsearch);
    snprintf(str, sizeof(str), "%d items", n);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, str), 29, str, C_MUTED, 255);

    /* list */
    rows = (w->ch - y0 - status_h - 4) / row_h;
    if (rows < 1) rows = 1;
    if (w->sel >= n) w->sel = -1;
    if (w->sel >= 0) {
        if (w->sel < w->scroll) w->scroll = w->sel;
        if (w->sel >= w->scroll + rows) w->scroll = w->sel - rows + 1;
    }
    if (w->scroll > 0 && w->scroll > n - rows) w->scroll = n - rows > 0 ? n - rows : 0;
    for (i = 0; i < rows; i++) { /* NOSONAR */
        int li = w->scroll + i;
        int ry = y0 + i * row_h;
        const RD_DirEnt *e;
        if (li >= n) break;
        e = &list[li];
        if (li == w->sel) {
            cv_round_rect_alpha(&w->cv, 156, ry + 2, w->cw - 168, row_h - 4, 8, C_ACCENT2, 85);
        }
        cv_draw_icon(&w->cv, e->isdir ? ICON_FOLDER : ICON_FILE, 166, ry + 6, 20);
        rd_text_draw(&w->cv, a, RD_FONT_UI, 196, ry + 21, e->name, C_TEXT, 255);
        if (e->isdir) {
            rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "Folder"), ry + 21, "Folder", C_DIM, 255);
        } else {
            char sz[32];
            rd_format_size(e->size, sz, sizeof(sz));
            rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, sz), ry + 21, sz, C_DIM, 255);
        }
    }
    if (n == 0) {
        rd_text_draw_center(&w->cv, a, RD_FONT_UI, 150 + (w->cw - 150) / 2, 120, "This folder is empty", C_DIM, 255);
    }

    /* action bar */
    {
        static const char *acts[6] = { "Copy", "Paste", "Rename", "Delete", "Perm", "Find" };
        int bar_y = w->ch - status_h - 32;
        int bw = (w->cw - 150 - 16) / 6;
        int bi;
        cv_fill_rect(&w->cv, 150, bar_y, w->cw - 150, 32, RD_RGB(16, 22, 34));
        cv_fill_rect(&w->cv, 150, bar_y, w->cw - 150, 1, C_BORDER);
        for (bi = 0; bi < 6; bi++) { /* NOSONAR */
            int bx = 158 + bi * bw;
            cv_round_rect(&w->cv, bx, bar_y + 4, bw - 6, 24, 6, (bi == 5 && w->fsearch[0]) ? RD_RGB(30, 64, 120) : C_SURFACE2);
            rd_text_draw_center(&w->cv, a, RD_FONT_SMALL, bx + (bw - 6) / 2, bar_y + 20, acts[bi], C_TEXT, 255);
        }
        if (w->fprompt) {
            const char *label = w->fprompt == 1 ? "Rename to: " : "Find name: ";
            cv_fill_rect(&w->cv, 150, w->ch - status_h, w->cw - 150, status_h, RD_RGB(40, 58, 96));
            rd_text_draw(&w->cv, a, RD_FONT_SMALL, 164, w->ch - 9, label, C_TEXT, 255);
            rd_text_draw(&w->cv, a, RD_FONT_SMALL, 164 + rd_text_width(a, RD_FONT_SMALL, label), w->ch - 9, w->fbuf, C_TEXT, 255);
        }
    }
    /* status bar */
    cv_fill_rect(&w->cv, 150, w->ch - status_h, w->cw - 150, status_h, RD_RGB(11, 15, 23));
    cv_fill_rect(&w->cv, 150, w->ch - status_h, w->cw - 150, 1, C_BORDER);
    snprintf(str, sizeof(str), "%d items  |  %s%s%s", n, w->cwd, w->fsearch[0] ? "  |  filter: " : "", w->fsearch);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 164, w->ch - 9, str, C_MUTED, 255);
    rd_present(a, w->client, &w->cv);
}

static int is_archive_name(const char *name)
{
    return strstr(name, ".tar") != 0 || strstr(name, ".cpio") != 0 || strstr(name, ".Z") != 0;
}

static void files_place_click(Desktop *dt, int idx, int y)
{
    Win *w = &dt->wins[idx];
    int row = (y - 44) / 38;
    if (y >= 44 && row >= 0 && row < 4) {
        strcpy(w->cwd, places_path[row]);
        w->sel = -1;
        w->scroll = 0;
        app_files_draw(dt, idx);
    }
}

static void files_go_up(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    char *slash = strrchr(w->cwd, '/');
    if (slash && slash != w->cwd) {
        *slash = 0;
    } else {
        strcpy(w->cwd, "/");
    }
    w->sel = -1;
    w->scroll = 0;
    app_files_draw(dt, idx);
}

static void files_copy_sel(Desktop *dt, const Win *w, const RD_DirEnt *list, int n)
{
    char src[1024];
    if (w->sel < 0 || w->sel >= n) return;
    join_path(src, (int)sizeof(src), w->cwd, list[w->sel].name);
    strncpy(dt->clip_path, src, sizeof(dt->clip_path) - 1);
    dt->clip_path[sizeof(dt->clip_path) - 1] = 0;
    strncpy(dt->clip_name, list[w->sel].name, sizeof(dt->clip_name) - 1);
    dt->clip_name[sizeof(dt->clip_name) - 1] = 0;
}

static void files_paste(Desktop *dt, const Win *w)
{
    FILE *in;
    FILE *out;
    char dst[1024];
    const char *slash;
    unsigned char buf[4096];
    size_t rn;
    if (!dt->clip_path[0]) return;
    in = fopen(dt->clip_path, "rb");
    if (!in) return;
    slash = strrchr(dt->clip_name, '/');
    join_path(dst, (int)sizeof(dst), w->cwd, slash ? slash + 1 : dt->clip_name);
    out = fopen(dst, "wb");
    if (out) {
        while ((rn = fread(buf, 1, sizeof(buf), in)) > 0) fwrite(buf, 1, rn, out);
        fclose(out);
    }
    fclose(in);
}

static void files_rename_sel(Win *w, const RD_DirEnt *list, int n)
{
    if (w->sel < 0 || w->sel >= n) return;
    w->fprompt = 1;
    strncpy(w->fbuf, list[w->sel].name, sizeof(w->fbuf) - 1);
    w->fbuf[sizeof(w->fbuf) - 1] = 0;
}

static void files_delete_sel(Win *w, const RD_DirEnt *list, int n)
{
    char src[1024];
    if (w->sel < 0 || w->sel >= n) return;
    join_path(src, (int)sizeof(src), w->cwd, list[w->sel].name);
    if (list[w->sel].isdir) rmdir(src);
    else unlink(src);
    w->sel = -1;
}

static void files_perm_sel(Win *w, const RD_DirEnt *list, int n)
{
    char src[1024];
    struct stat st;
    mode_t nm;
    if (w->sel < 0 || w->sel >= n) return;
    join_path(src, (int)sizeof(src), w->cwd, list[w->sel].name);
    if (stat(src, &st) != 0) return;
    nm = (st.st_mode & 0777);
    if (nm & 0111) nm = nm & ~0111;
    else nm = nm | 0111;
    chmod(src, nm);
}

static void files_find_prompt(Win *w)
{
    w->fprompt = 2;
    strncpy(w->fbuf, w->fsearch, sizeof(w->fbuf) - 1);
    w->fbuf[sizeof(w->fbuf) - 1] = 0;
}

static int files_toolbar_action(Desktop *dt, int idx, int x, int y)
{
    Win *w = &dt->wins[idx];
    RD_DirEnt list[RD_MAX_FILES];
    int n;
    int bw;
    int bi;
    if (!(x >= 150 && y >= w->ch - 58 && y < w->ch - 26)) return 0;
    bw = (w->cw - 150 - 16) / 6;
    bi = (x - 158) / bw;
    if (bi < 0 || bi > 5) return 1;
    n = files_scan(w->cwd, list, RD_MAX_FILES, w->fsearch);
    if (bi == 0) files_copy_sel(dt, w, list, n);
    else if (bi == 1) files_paste(dt, w);
    else if (bi == 2) files_rename_sel(w, list, n);
    else if (bi == 3) files_delete_sel(w, list, n);
    else if (bi == 4) files_perm_sel(w, list, n);
    else files_find_prompt(w);
    w->scroll = 0;
    w->sel = -1;
    app_files_draw(dt, idx);
    return 1;
}

static void files_row_click(Desktop *dt, int idx, const RD_DirEnt *list, int n, int y)
{
    Win *w = &dt->wins[idx];
    int row;
    long now;
    int dbl;
    char path[1024];
    if (!(y >= 54 && y < w->ch - 58)) return;
    row = (y - 54) / 32 + w->scroll;
    if (row < 0 || row >= n) return;
    now = rd_now_ms();
    dbl = (row == w->last_sel && now - w->last_click_ms < 600);
    w->last_sel = row;
    w->last_click_ms = now;
    if (dbl && list[row].isdir) {
        join_path(path, (int)sizeof(path), w->cwd, list[row].name);
        strncpy(w->cwd, path, sizeof(w->cwd) - 1);
        w->cwd[sizeof(w->cwd) - 1] = 0;
        w->sel = -1;
        w->scroll = 0;
    } else if (dbl && !list[row].isdir && is_archive_name(list[row].name)) {
        join_path(path, (int)sizeof(path), w->cwd, list[row].name);
        strncpy(dt->arch_req, path, sizeof(dt->arch_req) - 1);
        dt->arch_req[sizeof(dt->arch_req) - 1] = 0;
        rd_launch_app(dt, RD_ACTION_ARCH);
        w->sel = row;
    } else {
        w->sel = row;
    }
    app_files_draw(dt, idx);
}

void app_files_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    RD_DirEnt list[RD_MAX_FILES];
    int n;
    (void)button;
    if (x < 150) {
        files_place_click(dt, idx, y);
        return;
    }
    if (y < 48) {
        if (x >= 164 && x <= 226 && y >= 10 && y <= 38) files_go_up(dt, idx);
        return;
    }
    if (files_toolbar_action(dt, idx, x, y)) return;
    n = files_scan(w->cwd, list, RD_MAX_FILES, w->fsearch);
    files_row_click(dt, idx, list, n, y);
}

void app_files_key(Desktop *dt, int idx, XKeyEvent *ev)
{
    Win *w = &dt->wins[idx];
    char buf[16];
    KeySym ks = 0;
    XComposeStatus cs;
    int n;
    if (!w->fprompt) return;
    memset(&cs, 0, sizeof(cs));
    memset(buf, 0, sizeof(buf));
    n = XLookupString(ev, buf, 15, &ks, &cs);
    if (ks == XK_Escape) {
        w->fprompt = 0;
        w->fbuf[0] = 0;
    } else if (ks == XK_Return || ks == XK_KP_Enter) {
        if (w->fprompt == 1 && w->fbuf[0] && w->sel >= 0) {
            RD_DirEnt list[RD_MAX_FILES];
            int cnt = files_scan(w->cwd, list, RD_MAX_FILES, w->fsearch);
            if (w->sel < cnt) {
                char src[1024];
                char dst[1024];
                join_path(src, (int)sizeof(src), w->cwd, list[w->sel].name);
                join_path(dst, (int)sizeof(dst), w->cwd, w->fbuf);
                rename(src, dst);
            }
        } else if (w->fprompt == 2) {
            strncpy(w->fsearch, w->fbuf, sizeof(w->fsearch) - 1);
            w->fsearch[sizeof(w->fsearch) - 1] = 0;
        }
        w->fprompt = 0;
    } else if (ks == XK_BackSpace) {
        size_t l = strlen(w->fbuf);
        if (l > 0) w->fbuf[l - 1] = 0;
    } else if (n == 1 && buf[0] >= 32 && buf[0] < 127) {
        size_t l = strlen(w->fbuf);
        if (l + 1 < sizeof(w->fbuf)) {
            w->fbuf[l] = buf[0];
            w->fbuf[l + 1] = 0;
        }
    } else {
        return;
    }
    app_files_draw(dt, idx);
}

void app_editor_init(Win *w)
{
    FILE *fp;
    strcpy(w->epath, "/work/reunix/notes.txt");
    w->elen = 0;
    w->ecursor = 0;
    w->escroll = 0;
    w->edirty = 0;
    w->status[0] = 0;
    fp = fopen(w->epath, "r");
    if (fp) {
        w->elen = (int)fread(w->ebuf, 1, sizeof(w->ebuf) - 1, fp);
        fclose(fp);
        w->ebuf[w->elen] = 0;
        snprintf(w->status, sizeof(w->status), "Opened %s", w->epath);
    } else {
        static const char *def =
            "Welcome to ReUnix Desktop 1.0 Preview (ReUnix Modern)\n\n"
            "This is a native C/Xlib application running on\n"
            "AT&T System V Release 4.2 (UnixWare 1.0).\n\n"
            "Text is anti-aliased by FreeType 2.1.10 using the\n"
            "original Type 1 fonts in the USL X11R5 base.\n\n"
            "The display is the USL XWIN WGS X11R5 server:\n"
            "1280x1024, 8-bit PseudoColor, SHAPE extension.\n\n"
            "Press Ctrl+S to save this file to /work/reunix/notes.txt.\n";
        w->elen = (int)strlen(def);
        memcpy(w->ebuf, def, (size_t)w->elen + 1);
        snprintf(w->status, sizeof(w->status), "New document");
    }
    w->ecursor = w->elen;
}

static void editor_save(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    FILE *fp = fopen(w->epath, "w");
    if (!fp) {
        snprintf(w->status, sizeof(w->status), "Save failed: %s", w->epath);
    } else {
        fwrite(w->ebuf, 1, (size_t)w->elen, fp);
        fclose(fp);
        w->edirty = 0;
        snprintf(w->status, sizeof(w->status), "Saved %d bytes to %s", w->elen, w->epath);
    }
    app_editor_draw(dt, idx);
}

static int editor_line_starts(const Win *w, int *starts)
{
    int i;
    int nlines = 1;
    starts[0] = 0;
    for (i = 0; i < w->elen && nlines < 1024; i++) {
        if (w->ebuf[i] == 10) starts[nlines++] = i + 1;

    }
    return nlines;
}

static int editor_current_line(const Win *w, const int *starts, int nlines)
{
    int i;
    int cur = 0;
    for (i = 0; i < nlines; i++) {
        if (starts[i] <= w->ecursor) cur = i;
    }
    return cur;
}

static void editor_draw_lines(Desktop *dt, int idx, const int *starts, int nlines, int cur_line)
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int line_h = 18;
    int top = 54;
    int status_h = 26;
    int visible = (w->ch - top - status_h - 6) / line_h;
    int i;
    char num[16];
    if (visible < 1) visible = 1;
    if (cur_line < w->escroll) w->escroll = cur_line;
    if (cur_line >= w->escroll + visible) w->escroll = cur_line - visible + 1;
    if (w->escroll < 0) w->escroll = 0;
    for (i = 0; i < visible; i++) {
        int li = w->escroll + i;
        int yy = top + i * line_h;
        int start;
        int end;
        int prefix;
        int cx;
        if (li >= nlines) break;
        start = starts[li];
        end = (li + 1 < nlines) ? starts[li + 1] - 1 : w->elen;
        snprintf(num, sizeof(num), "%d", li + 1);
        rd_text_draw(&w->cv, a, RD_FONT_SMALL, 40 - rd_text_width(a, RD_FONT_SMALL, num), yy + 13, num, C_DIM, 255);
        rd_text_draw_n(&w->cv, a, RD_FONT_MONO, 54, yy + 13, w->ebuf + start, end - start, C_TEXT, 255);
        if (li != cur_line) continue;
        prefix = w->ecursor - start;
        if (prefix < 0) prefix = 0;
        if (prefix > end - start) prefix = end - start;
        cx = 54 + rd_text_width_n(a, RD_FONT_MONO, w->ebuf + start, prefix);
        cv_fill_rect(&w->cv, cx, yy + 1, 2, line_h - 2, C_ACCENT);
    }
}

static void editor_draw_status(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int status_h = 26;
    char num[16];
    const char *lbl;
    cv_fill_rect(&w->cv, 0, w->ch - status_h, w->cw, status_h, w->eprompt ? RD_RGB(40, 58, 96) : RD_RGB(11, 15, 23));
    cv_fill_rect(&w->cv, 0, w->ch - status_h, w->cw, 1, C_BORDER);
    if (w->eprompt) {
        if (w->eprompt == 1) lbl = "Open file: ";
        else if (w->eprompt == 2) lbl = "Save as: ";
        else lbl = "Find: ";
        rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, w->ch - 9, lbl, C_TEXT, 255);
        rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14 + rd_text_width(a, RD_FONT_SMALL, lbl), w->ch - 9, w->ebuf2, C_TEXT, 255);
    } else {
        rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, w->ch - 9, w->status, C_MUTED, 255);
    }
    snprintf(num, sizeof(num), "%d bytes%s", w->elen, w->edirty ? "  |  modified" : "");
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 14 - rd_text_width(a, RD_FONT_SMALL, num), w->ch - 9, num,
                 w->edirty ? C_YELLOW : C_DIM, 255);
}

void app_editor_draw(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int line_starts[1024];
    int nlines;
    int cur_line;
    const char *hint = "Ctrl+S Save  Ctrl+O Open  Ctrl+W Save As  Ctrl+F Find";
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_EDITOR, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "ReUnix Editor", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 156, 27, w->epath, C_MUTED, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, hint), 27, hint, C_DIM, 255);
    nlines = editor_line_starts(w, line_starts);
    cur_line = editor_current_line(w, line_starts, nlines);
    editor_draw_lines(dt, idx, line_starts, nlines, cur_line);
    editor_draw_status(dt, idx);
    rd_present(a, w->client, &w->cv);
}

void app_editor_key(Desktop *dt, int idx, XKeyEvent *ev)
{
    Win *w = &dt->wins[idx];
    char buf[16];
    KeySym ks = 0;
    XComposeStatus cs;
    int n;
    memset(&cs, 0, sizeof(cs));
    memset(buf, 0, sizeof(buf));
    n = XLookupString(ev, buf, 15, &ks, &cs);
    if (w->eprompt) {
        if (ks == XK_Escape) {
            w->eprompt = 0;
            w->ebuf2[0] = 0;
        } else if (ks == XK_Return || ks == XK_KP_Enter) {
            if (w->eprompt == 1 && w->ebuf2[0]) {
                FILE *fp = fopen(w->ebuf2, "r");
                if (fp) {
                    w->elen = (int)fread(w->ebuf, 1, sizeof(w->ebuf) - 1, fp);
                    fclose(fp);
                    w->ebuf[w->elen] = 0;
                    w->ecursor = 0;
                    w->escroll = 0;
                    w->edirty = 0;
                    strncpy(w->epath, w->ebuf2, sizeof(w->epath) - 1);
                    w->epath[sizeof(w->epath) - 1] = 0;
                    snprintf(w->status, sizeof(w->status), "Opened %s (%d bytes)", w->epath, w->elen);
                } else {
                    snprintf(w->status, sizeof(w->status), "Cannot open %s", w->ebuf2);
                }
            } else if (w->eprompt == 2 && w->ebuf2[0]) {
                strncpy(w->epath, w->ebuf2, sizeof(w->epath) - 1);
                w->epath[sizeof(w->epath) - 1] = 0;
                w->eprompt = 0;
                editor_save(dt, idx);
                return;
            } else if (w->eprompt == 3 && w->ebuf2[0]) {
                size_t fl = strlen(w->ebuf2);
                int found = -1;
                int i;
                for (i = w->ecursor; i + (int)fl <= w->elen; i++) { /* NOSONAR */
                    if (memcmp(w->ebuf + i, w->ebuf2, fl) == 0) { found = i; break; }
                }
                for (i = 0; found < 0 && i < w->ecursor && i + (int)fl <= w->elen; i++) { /* NOSONAR */
                    if (memcmp(w->ebuf + i, w->ebuf2, fl) == 0) { found = i; break; }
                }
                if (found >= 0) {
                    w->ecursor = found + (int)fl;
                    w->ematch = found;
                    snprintf(w->status, sizeof(w->status), "Found '%s' at byte %d", w->ebuf2, found);
                } else {
                    snprintf(w->status, sizeof(w->status), "Not found: %s", w->ebuf2);
                }
            }
            w->eprompt = 0;
        } else if (ks == XK_BackSpace) {
            size_t l = strlen(w->ebuf2);
            if (l > 0) w->ebuf2[l - 1] = 0;
        } else if (n == 1 && buf[0] >= 32 && buf[0] < 127) {
            size_t l = strlen(w->ebuf2);
            if (l + 1 < sizeof(w->ebuf2)) {
                w->ebuf2[l] = buf[0];
                w->ebuf2[l + 1] = 0;
            }
        } else {
            return;
        }
        app_editor_draw(dt, idx);
        return;
    }
    if ((ev->state & ControlMask) && (ks == XK_s || ks == XK_S || (n > 0 && buf[0] == 19))) {
        editor_save(dt, idx);
        return;
    }
    if ((ev->state & ControlMask) && (ks == XK_o || ks == XK_O || (n > 0 && buf[0] == 15))) {
        w->eprompt = 1;
        strncpy(w->ebuf2, w->epath, sizeof(w->ebuf2) - 1);
        w->ebuf2[sizeof(w->ebuf2) - 1] = 0;
        app_editor_draw(dt, idx);
        return;
    }
    if ((ev->state & ControlMask) && (ks == XK_w || ks == XK_W || (n > 0 && buf[0] == 23))) {
        w->eprompt = 2;
        strncpy(w->ebuf2, w->epath, sizeof(w->ebuf2) - 1);
        w->ebuf2[sizeof(w->ebuf2) - 1] = 0;
        app_editor_draw(dt, idx);
        return;
    }
    if ((ev->state & ControlMask) && (ks == XK_f || ks == XK_F || (n > 0 && buf[0] == 6))) {
        w->eprompt = 3;
        w->ebuf2[0] = 0;
        app_editor_draw(dt, idx);
        return;
    }
    if (ks == XK_BackSpace) {
        if (w->ecursor > 0) {
            memmove(w->ebuf + w->ecursor - 1, w->ebuf + w->ecursor, (size_t)(w->elen - w->ecursor));
            w->ecursor--;
            w->elen--;
            w->edirty = 1;
        }
    } else if (ks == XK_Return || ks == XK_KP_Enter) {
        if (w->elen < (int)sizeof(w->ebuf) - 1) {
            memmove(w->ebuf + w->ecursor + 1, w->ebuf + w->ecursor, (size_t)(w->elen - w->ecursor));
            w->ebuf[w->ecursor] = '\n';
            w->ecursor++;
            w->elen++;
            w->edirty = 1;
        }
    } else if (ks == XK_Tab) {
        int k;
        for (k = 0; k < 4 && w->elen < (int)sizeof(w->ebuf) - 1; k++) { /* NOSONAR */
            memmove(w->ebuf + w->ecursor + 1, w->ebuf + w->ecursor, (size_t)(w->elen - w->ecursor));
            w->ebuf[w->ecursor] = ' ';
            w->ecursor++;
            w->elen++;
            w->edirty = 1;
        }
    } else if (ks == XK_Left) {
        if (w->ecursor > 0) w->ecursor--;
    } else if (ks == XK_Right) {
        if (w->ecursor < w->elen) w->ecursor++;
    } else if (n >= 1 && (unsigned char)buf[0] >= 32 && (unsigned char)buf[0] < 127 &&
               w->elen < (int)sizeof(w->ebuf) - 1) {
        memmove(w->ebuf + w->ecursor + 1, w->ebuf + w->ecursor, (size_t)(w->elen - w->ecursor));
        w->ebuf[w->ecursor] = buf[0];
        w->ecursor++;
        w->elen++;
        w->edirty = 1;
    }
    app_editor_draw(dt, idx);
}

static void info_row(Desktop *dt, Win *w, int y, const char *label, const char *value)
{
    RApp *a = &dt->g;
    cv_round_rect_alpha(&w->cv, 20, y, w->cw - 40, 34, 9, RD_RGB(24, 32, 48), 255);
    cv_round_rect_border(&w->cv, 20, y, w->cw - 40, 34, 9, C_BORDER, 160, 1);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 34, y + 22, label, C_MUTED, 255);
    rd_text_draw(&w->cv, a, RD_FONT_UI, 186, y + 22, value, C_TEXT, 255);
}

void app_info_draw(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int y;

    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));

    cv_round_rect_grad(&w->cv, 20, 18, w->cw - 40, 104, 16, RD_RGB(39, 55, 88), RD_RGB(23, 34, 58));
    cv_round_rect_border(&w->cv, 20, 18, w->cw - 40, 104, 16, C_ACCENT, 110, 1);
    cv_round_rect_grad(&w->cv, 40, 42, 56, 56, 14, RD_RGB(96, 165, 250), RD_RGB(37, 99, 235));
    cv_draw_icon(&w->cv, ICON_APP, 48, 50, 40);
    rd_text_draw(&w->cv, a, RD_FONT_HEAD, 112, 67, "ReUnix Desktop", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 113, 92, "ReUnix Modern  |  AT&T System V Release 4.2  |  UnixWare 1.0", C_ACCENT, 255);
    cv_round_rect(&w->cv, w->cw - 110, 34, 76, 24, 12, RD_RGB(30, 64, 120));
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, w->cw - 72, 50, "v1.0.0", C_TEXT, 255);

    y = 136;
    info_row(dt, w, y, "Operating system", "AT&T System V Release 4.2  |  UnixWare 1.0  |  i386"); y += 38;
    info_row(dt, w, y, "Host", "uxw  |  SVR4.2 kernel 4.2.1"); y += 38;
    info_row(dt, w, y, "X server", "USL XWIN WGS (VGA256) r4  |  X11 protocol 11.0"); y += 38;
    info_row(dt, w, y, "Display", "1280x1024  |  8-bit PseudoColor  |  SHAPE extension"); y += 38;
    info_row(dt, w, y, "UI toolkit", "ReUnix C11 Xlib canvas  |  SDF vectors  |  dithered 8-bit"); y += 38;
    info_row(dt, w, y, "Text rendering", "FreeType 2.1.10  |  anti-aliased Type 1 fonts"); y += 38;
    info_row(dt, w, y, "Window manager", "ReUnix WM  |  SHAPE rounded corners  |  compositor-less"); y += 38;
    info_row(dt, w, y, "Session", "S99reunix-desktop autostart  |  no xdm login");

    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 34, w->ch - 16, "C11  |  Xlib  |  FreeType  |  AT&T UNIX System V", C_DIM, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 34 - rd_text_width(a, RD_FONT_SMALL, "ReUnix Desktop 1.0 Preview"),
                 w->ch - 16, "ReUnix Desktop 1.0 Preview", C_DIM, 255);
    rd_present(a, w->client, &w->cv);
}
