/* ReUnix project code; not part of original Research Unix V7.
 * Framebuffer DDX and software compositor for the ReUnix X11 display server:
 * back buffer over /dev/fb0, per-window pixel stores, decorations, panel. */

#include "x11_internal.h"
#include "x11_font.h"

struct x11_client x11_clients[X11_MAX_CLIENTS];
struct x11_window x11_windows[X11_MAX_WINDOWS];
struct x11_pixmap x11_pixmaps[X11_MAX_PIXMAPS];
struct x11_gc x11_gcs[X11_MAX_GCS];
struct x11_selection x11_selections[X11_MAX_SELECTIONS];

uint32_t x11_screen_width = 1280U;
uint32_t x11_screen_height = 720U;
int32_t x11_pointer_x = 640;
int32_t x11_pointer_y = 360;
uint32_t x11_buttons = 0U;
uint16_t x11_mod_state = 0U;
uint32_t x11_focus_window = 0U;
int x11_current_workspace = 1;
uint32_t x11_time_now = 0U;
int x11_fb_fd = -1;
int x11_mouse_fd = -1;
int x11_kbd_fd = -1;

static struct reunix_fb_info fb_info;
static uint32_t *backbuf = NULL;
static uint32_t backbuf_bytes = 0U;
static int backbuf_mmapped = 0;

struct panel_hit {
    int kind; /* 0 none, 1 workspace, 2 task */
    int value;
    int16_t x, y;
    uint16_t w, h;
};
static struct panel_hit panel_hits[12];
static int panel_hit_count = 0;

static int in_rect_list(const struct x11_rect *rects, int n, int x, int y)
{
    int i;
    for (i = 0; i < n; i++) {
        if (x >= rects[i].x && y >= rects[i].y &&
            x < (int)rects[i].x + (int)rects[i].w &&
            y < (int)rects[i].y + (int)rects[i].h)
            return 1;
    }
    return 0;
}

int x11_shape_contains(const struct x11_window *w, const struct x11_rect *rects,
                       int nrects, int x, int y)
{
    (void)w;
    if (nrects <= 0)
        return 1;
    return in_rect_list(rects, nrects, x, y);
}

uint32_t *x11_alloc_pixels(uint32_t w, uint32_t h, int *mmapped)
{
    uint32_t bytes;
    struct v7_mmap_req mreq;
    uint32_t *p;

    if (mmapped != NULL)
        *mmapped = 0;
    if (w == 0U || h == 0U || w > 4096U || h > 4096U)
        return NULL;
    bytes = w * h * 4U;
    if (bytes / 4U != w * h)
        return NULL;
    memset(&mreq, 0, sizeof(mreq));
    mreq.len = bytes;
    mreq.prot = V7_PROT_READ | V7_PROT_WRITE;
    mreq.flags = V7_MAP_PRIVATE | V7_MAP_ANON;
    mreq.fd = -1;
    p = (uint32_t *)v7_mmap_raw(&mreq);
    if (p != NULL && p != (uint32_t *)(uint32_t)-1) {
        if (mmapped != NULL)
            *mmapped = 1;
        memset(p, 0, bytes);
        return p;
    }
    p = (uint32_t *)malloc(bytes);
    if (p == NULL)
        return NULL;
    memset(p, 0, bytes);
    return p;
}

void x11_free_pixels(uint32_t *pixels, uint32_t w, uint32_t h, int mmapped)
{
    if (pixels == NULL)
        return;
    if (mmapped)
        v7_munmap((uint32_t)(uintptr_t)pixels, w * h * 4U);
    else
        free(pixels);
}

struct x11_window *x11_window_at(uint32_t id)
{
    int i;
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        if (x11_windows[i].used && x11_windows[i].id == id)
            return &x11_windows[i];
    }
    return NULL;
}

struct x11_pixmap *x11_pixmap_at(uint32_t id)
{
    int i;
    for (i = 0; i < X11_MAX_PIXMAPS; i++) {
        if (x11_pixmaps[i].used && x11_pixmaps[i].id == id)
            return &x11_pixmaps[i];
    }
    return NULL;
}

struct x11_gc *x11_gc_at(uint32_t id)
{
    int i;
    for (i = 0; i < X11_MAX_GCS; i++) {
        if (x11_gcs[i].used && x11_gcs[i].id == id)
            return &x11_gcs[i];
    }
    return NULL;
}

uint32_t *x11_drawable_pixels(uint32_t id, uint32_t *w, uint32_t *h, uint8_t *depth)
{
    struct x11_window *win = x11_window_at(id);
    struct x11_pixmap *pm;
    if (win != NULL) {
        if (w != NULL) *w = win->w;
        if (h != NULL) *h = win->h;
        if (depth != NULL) *depth = win->depth;
        return win->pixels;
    }
    pm = x11_pixmap_at(id);
    if (pm != NULL) {
        if (w != NULL) *w = pm->w;
        if (h != NULL) *h = pm->h;
        if (depth != NULL) *depth = pm->depth;
        return pm->pixels;
    }
    return NULL;
}

void x11_fill_rect_px(uint32_t *dst, uint32_t dst_w, uint32_t dst_h, int x, int y,
                      int width, int height, uint32_t color)
{
    int x0 = x, y0 = y, x1 = x + width, y1 = y + height, r, c;
    if (dst == NULL)
        return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > (int)dst_w) x1 = (int)dst_w;
    if (y1 > (int)dst_h) y1 = (int)dst_h;
    color |= 0xff000000U;
    for (r = y0; r < y1; r++) {
        uint32_t *line = dst + (uint32_t)r * dst_w;
        for (c = x0; c < x1; c++)
            line[c] = color;
    }
}

void x11_text_px(uint32_t *dst, uint32_t dst_w, uint32_t dst_h, int x, int y,
                 const char *text, uint32_t len, uint32_t color)
{
    uint32_t i;
    int row, col;
    for (i = 0; i < len; i++) {
        char ch = text[i];
        int gx = x + (int)(i * 6U);
        for (row = 0; row < 7; row++) {
            uint8_t bits = x11_font_row(ch, row);
            for (col = 0; col < 5; col++) {
                if (bits & (1U << (4 - col))) {
                    int px = gx + col;
                    int py = y + row - 6;
                    if (px >= 0 && py >= 0 && px < (int)dst_w && py < (int)dst_h)
                        dst[(uint32_t)py * dst_w + (uint32_t)px] = color | 0xff000000U;
                }
            }
        }
    }
}

void x11_line_px(uint32_t *dst, uint32_t dst_w, uint32_t dst_h, int x0, int y0,
                 int x1, int y1, uint32_t color)
{
    int dx = (x1 >= x0) ? (x1 - x0) : (x0 - x1);
    int dy = (y1 >= y0) ? (y1 - y0) : (y0 - y1);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    int guard = 0;
    for (;;) {
        int e2;
        if (dst != NULL && x0 >= 0 && y0 >= 0 &&
            x0 < (int)dst_w && y0 < (int)dst_h)
            dst[(uint32_t)y0 * dst_w + (uint32_t)x0] = color | 0xff000000U;
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
        if (++guard > 8192)
            break;
    }
}

static void blit_content(uint32_t *dst, uint32_t dw, uint32_t dh,
                         int dx, int dy, const uint32_t *src, int sw, int sh,
                         const struct x11_rect *clip_rects, int nclip)
{
    int y, x;
    if (src == NULL)
        return;
    for (y = 0; y < sh; y++) {
        int ty = dy + y;
        if (ty < 0 || ty >= (int)dh)
            continue;
        for (x = 0; x < sw; x++) {
            int tx = dx + x;
            if (tx < 0 || tx >= (int)dw)
                continue;
            if (nclip > 0 && !in_rect_list(clip_rects, nclip, tx, ty))
                continue;
            dst[(uint32_t)ty * dw + (uint32_t)tx] = src[(uint32_t)y * (uint32_t)sw + (uint32_t)x] | 0xff000000U;
        }
    }
}

static void draw_cursor(uint32_t *dst, uint32_t dw, uint32_t dh)
{
    static const char *arrow[14] = {
        "X...........",
        "XX..........",
        "XWX.........",
        "XWWX........",
        "XWWWX.......",
        "XWWWWX......",
        "XWWWWWX.....",
        "XWWWWWWX....",
        "XWWWWWWWX...",
        "XWWWWWXXXX..",
        "XWWXWWX.....",
        "XWX.XWWX....",
        "XX...XWWX...",
        "X.....XX...."
    };
    int r, c;
    for (r = 0; r < 14; r++) {
        for (c = 0; c < 12; c++) {
            char ch = arrow[r][c];
            int px = x11_pointer_x + c;
            int py = x11_pointer_y + r;
            if (ch == '.' || px < 0 || py < 0 || px >= (int)dw || py >= (int)dh)
                continue;
            dst[(uint32_t)py * dw + (uint32_t)px] =
                (ch == 'X') ? 0xff101010U : 0xffffffffU;
        }
    }
}

int x11_current_ws_visible(const struct x11_window *frame)
{
    if (frame == NULL)
        return 0;
    return frame->workspace == x11_current_workspace;
}

static int top_level_kind(struct x11_window *w)
{
    if (w->is_frame)
        return 1;
    if (w->parent == X11_ROOT_WINDOW && w->frame_id == 0U && !w->is_root)
        return 1;
    return 0;
}

static void draw_frame_decoration(uint32_t *dst, uint32_t dw, uint32_t dh,
                                  struct x11_window *frame)
{
    struct x11_window *content = x11_window_at(frame->client_win);
    uint32_t accent = 0xff3daee9U;
    uint32_t title_bg = 0xff2b3440U;
    uint32_t text_color = 0xffe6edf3U;
    int focused = (content != NULL && content->id == x11_focus_window);
    int fx = frame->x, fy = frame->y;
    int fw = frame->w, fh = frame->h;
    char title[64];
    uint32_t tlen;
    int bx;

    if (!focused) {
        accent = 0xff4b5563U;
        title_bg = 0xff222a33U;
        text_color = 0xffb6c2cfU;
    }
    x11_fill_rect_px(dst, dw, dh, fx, fy, fw, fh, accent);
    x11_fill_rect_px(dst, dw, dh, fx + X11_FRAME_BORDER, fy + X11_FRAME_BORDER,
                     fw - 2 * X11_FRAME_BORDER, X11_TITLE_H - X11_FRAME_BORDER, title_bg);

    tlen = x11_window_title(content, title, sizeof(title));
    x11_fill_rect_px(dst, dw, dh, fx + X11_FRAME_BORDER, fy + 4, 3, 3, 0xff3daee9U);
    x11_text_px(dst, dw, dh, fx + 12, fy + 15, title, tlen, text_color);

    /* Close (rightmost), maximize, minimize buttons. */
    bx = fx + fw - X11_FRAME_BORDER - X11_BTN_SIZE - 3;
    x11_fill_rect_px(dst, dw, dh, bx, fy + 3, X11_BTN_SIZE, X11_BTN_SIZE, 0xffd64545U);
    x11_line_px(dst, dw, dh, bx + 4, fy + 7, bx + 11, fy + 14, 0xffffffffU);
    x11_line_px(dst, dw, dh, bx + 11, fy + 7, bx + 4, fy + 14, 0xffffffffU);
    bx -= (X11_BTN_SIZE + 3);
    x11_fill_rect_px(dst, dw, dh, bx, fy + 3, X11_BTN_SIZE, X11_BTN_SIZE, 0xff3d6ea9U);
    x11_line_px(dst, dw, dh, bx + 4, fy + 7, bx + 11, fy + 7, 0xffffffffU);
    x11_line_px(dst, dw, dh, bx + 4, fy + 14, bx + 11, fy + 14, 0xffffffffU);
    x11_line_px(dst, dw, dh, bx + 4, fy + 7, bx + 4, fy + 14, 0xffffffffU);
    x11_line_px(dst, dw, dh, bx + 11, fy + 7, bx + 11, fy + 14, 0xffffffffU);
    bx -= (X11_BTN_SIZE + 3);
    x11_fill_rect_px(dst, dw, dh, bx, fy + 3, X11_BTN_SIZE, X11_BTN_SIZE, 0xffc9a227U);
    x11_line_px(dst, dw, dh, bx + 4, fy + 14, bx + 11, fy + 14, 0xffffffffU);
}

void x11_render_all(void)
{
    uint32_t *dst = backbuf;
    uint32_t dw = x11_screen_width;
    uint32_t dh = x11_screen_height;
    int order[X11_MAX_WINDOWS];
    int count = 0, i, j;
    struct reunix_fb_blit blit;
    uint32_t band;

    if (dst == NULL || dw == 0U || dh == 0U)
        return;

    /* Breeze-dark desktop backdrop with subtle vertical gradient. */
    for (band = 0; band < dh; band++) {
        uint32_t t = (band * 20U) / (dh ? dh : 1U);
        uint32_t color = 0xff000000U |
                         ((0x12U + t) << 16) |
                         ((0x1aU + t) << 8) |
                         (0x24U + t);
        x11_fill_rect_px(dst, dw, dh, 0, (int)band, (int)dw, 1, color);
    }
    x11_fill_rect_px(dst, dw, dh, 0, 0, (int)dw, 2, 0xff3daee9U);

    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        if (x11_windows[i].used && x11_windows[i].mapped && top_level_kind(&x11_windows[i]))
            order[count++] = i;
    }
    for (i = 0; i < count - 1; i++) {
        for (j = i + 1; j < count; j++) {
            if (x11_windows[order[j]].z < x11_windows[order[i]].z) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }

    for (i = 0; i < count; i++) {
        struct x11_window *w = &x11_windows[order[i]];
        int ax = w->x, ay = w->y;
        if (w->is_frame) {
            struct x11_window *content = x11_window_at(w->client_win);
            struct x11_rect clip[X11_MAX_SHAPE_RECTS];
            int nclip = 0;
            if (!x11_current_ws_visible(w) || w->minimized)
                continue;
            draw_frame_decoration(dst, dw, dh, w);
            if (content != NULL && content->mapped && content->pixels != NULL) {
                int ox = w->x + content->x;
                int oy = w->y + content->y;
                if (content->n_shape_bounding > 0) {
                    for (j = 0; j < content->n_shape_bounding && nclip < X11_MAX_SHAPE_RECTS; j++) {
                        clip[nclip].x = (int16_t)(ox + content->shape_bounding[j].x);
                        clip[nclip].y = (int16_t)(oy + content->shape_bounding[j].y);
                        clip[nclip].w = content->shape_bounding[j].w;
                        clip[nclip].h = content->shape_bounding[j].h;
                        nclip++;
                    }
                } else {
                    clip[0].x = (int16_t)ox;
                    clip[0].y = (int16_t)oy;
                    clip[0].w = content->w;
                    clip[0].h = content->h;
                    nclip = 1;
                }
                blit_content(dst, dw, dh, ox, oy, content->pixels,
                             (int)content->w, (int)content->h, clip, nclip);
            }
        } else {
            if (w->pixels != NULL) {
                struct x11_rect clip[X11_MAX_SHAPE_RECTS];
                int nclip = 0;
                if (w->n_shape_bounding > 0) {
                    for (j = 0; j < w->n_shape_bounding && nclip < X11_MAX_SHAPE_RECTS; j++) {
                        clip[nclip].x = (int16_t)(ax + w->shape_bounding[j].x);
                        clip[nclip].y = (int16_t)(ay + w->shape_bounding[j].y);
                        clip[nclip].w = w->shape_bounding[j].w;
                        clip[nclip].h = w->shape_bounding[j].h;
                        nclip++;
                    }
                }
                blit_content(dst, dw, dh, ax, ay, w->pixels, (int)w->w, (int)w->h, clip, nclip);
            }
        }
    }

    /* Bottom panel: workspaces, task buttons, clock. */
    panel_hit_count = 0;
    {
        int py = (int)dh - X11_PANEL_H;
        int x;
        char clockbuf[16];
        int secs = (int)(x11_time_now % 86400U);
        int hh = secs / 3600, mm = (secs / 60) % 60, ss = secs % 60;
        x11_fill_rect_px(dst, dw, dh, 0, py, (int)dw, X11_PANEL_H, 0xff161b22U);
        x11_fill_rect_px(dst, dw, dh, 0, py, (int)dw, 1, 0xff2c3643U);
        x = 6;
        for (i = 0; i < X11_WORKSPACES; i++) {
            uint32_t bg = (i + 1 == x11_current_workspace) ? 0xff3daee9U : 0xff28313cU;
            char label[2];
            x11_fill_rect_px(dst, dw, dh, x, py + 4, 26, 20, bg);
            label[0] = (char)('1' + i);
            label[1] = '\0';
            x11_text_px(dst, dw, dh, x + 10, py + 18, label, 1, 0xffffffffU);
            if (panel_hit_count < 12) {
                panel_hits[panel_hit_count].kind = 1;
                panel_hits[panel_hit_count].value = i + 1;
                panel_hits[panel_hit_count].x = (int16_t)x;
                panel_hits[panel_hit_count].y = (int16_t)(py + 4);
                panel_hits[panel_hit_count].w = 26;
                panel_hits[panel_hit_count].h = 20;
                panel_hit_count++;
            }
            x += 30;
        }
        x += 8;
        for (i = 0; i < X11_MAX_WINDOWS && panel_hit_count < 12; i++) {
            struct x11_window *w = &x11_windows[i];
            char title[40];
            uint32_t tl;
            int bw;
            if (!w->used || !w->is_frame || !w->mapped || !x11_current_ws_visible(w))
                continue;
            if (x > (int)dw - 180)
                break;
            tl = x11_window_title(x11_window_at(w->client_win), title, sizeof(title));
            if (tl > 16U) tl = 16U;
            bw = (int)tl * 6 + 12;
            {
                uint32_t bg = (w->client_win == x11_focus_window) ? 0xff2f5f8aU : 0xff28313cU;
                x11_fill_rect_px(dst, dw, dh, x, py + 4, bw, 20, bg);
                x11_text_px(dst, dw, dh, x + 6, py + 18, title, tl, 0xffe6edf3U);
            }
            panel_hits[panel_hit_count].kind = 2;
            panel_hits[panel_hit_count].value = (int)w->client_win;
            panel_hits[panel_hit_count].x = (int16_t)x;
            panel_hits[panel_hit_count].y = (int16_t)(py + 4);
            panel_hits[panel_hit_count].w = (uint16_t)bw;
            panel_hits[panel_hit_count].h = 20;
            panel_hit_count++;
            x += bw + 4;
        }
        clockbuf[0] = (char)('0' + (hh / 10) % 10);
        clockbuf[1] = (char)('0' + hh % 10);
        clockbuf[2] = ':';
        clockbuf[3] = (char)('0' + mm / 10);
        clockbuf[4] = (char)('0' + mm % 10);
        clockbuf[5] = ':';
        clockbuf[6] = (char)('0' + ss / 10);
        clockbuf[7] = (char)('0' + ss % 10);
        clockbuf[8] = '\0';
        x11_text_px(dst, dw, dh, (int)dw - 8 - 8 * 6, py + 18, clockbuf, 8, 0xffd0d7deU);
    }

    draw_cursor(dst, dw, dh);

    if (x11_fb_fd >= 0) {
        memset(&blit, 0, sizeof(blit));
        blit.x = 0;
        blit.y = 0;
        blit.width = x11_screen_width;
        blit.height = x11_screen_height;
        blit.src_stride_pixels = x11_screen_width;
        blit.pixels = backbuf;
        v7_ioctl(x11_fb_fd, REUNIX_FB_IOCTL_BLIT_RECT, &blit);
    }
}

void x11_panel_click(int x, int y)
{
    int i;
    for (i = 0; i < panel_hit_count; i++) {
        if (x >= panel_hits[i].x && y >= panel_hits[i].y &&
            x < panel_hits[i].x + panel_hits[i].w &&
            y < panel_hits[i].y + panel_hits[i].h) {
            if (panel_hits[i].kind == 1) {
                x11_switch_workspace(panel_hits[i].value);
            } else if (panel_hits[i].kind == 2) {
                uint32_t content = (uint32_t)panel_hits[i].value;
                struct x11_window *cw = x11_window_at(content);
                if (cw != NULL && cw->frame_id != 0U) {
                    struct x11_window *fr = x11_window_at(cw->frame_id);
                    if (fr != NULL && fr->minimized) {
                        fr->minimized = 0;
                    }
                }
                x11_focus_set(content, 1);
                if (cw != NULL && cw->frame_id != 0U) {
                    struct x11_window *fr = x11_window_at(cw->frame_id);
                    x11_raise_window(fr != NULL ? fr : cw);
                }
            }
            return;
        }
    }
}

int x11_fb_init(void)
{
    struct v7_mmap_req mreq;
    uint32_t bytes;

    x11_fb_fd = v7_open("/dev/fb0", 2);
    if (x11_fb_fd < 0 || v7_ioctl(x11_fb_fd, REUNIX_FB_IOCTL_GET_INFO, &fb_info) < 0) {
        printf("FAIL Xorg: /dev/fb0 unavailable\n");
        return -1;
    }
    x11_screen_width = fb_info.width;
    x11_screen_height = fb_info.height;
    x11_pointer_x = (int32_t)(fb_info.width / 2U);
    x11_pointer_y = (int32_t)(fb_info.height / 2U);

    bytes = x11_screen_width * x11_screen_height * 4U;
    memset(&mreq, 0, sizeof(mreq));
    mreq.len = bytes;
    mreq.prot = V7_PROT_READ | V7_PROT_WRITE;
    mreq.flags = V7_MAP_PRIVATE | V7_MAP_ANON;
    mreq.fd = -1;
    backbuf = (uint32_t *)v7_mmap_raw(&mreq);
    if (backbuf == NULL || backbuf == (uint32_t *)(uint32_t)-1) {
        printf("FAIL Xorg: backbuf mmap failed\n");
        return -1;
    }
    backbuf_bytes = bytes;
    backbuf_mmapped = 1;

    x11_mouse_fd = v7_open("/dev/mouse", 0);
    x11_kbd_fd = v7_open("/dev/kbd", 0);
    return 0;
}

void x11_fb_shutdown(void)
{
    if (x11_fb_fd >= 0) {
        v7_close(x11_fb_fd);
        x11_fb_fd = -1;
    }
    if (backbuf != NULL) {
        if (backbuf_mmapped)
            v7_munmap((uint32_t)(uintptr_t)backbuf, backbuf_bytes);
        backbuf = NULL;
    }
}

int x11_fb_set_mode(uint32_t width, uint32_t height)
{
    struct reunix_fb_mode mode;
    struct v7_mmap_req mreq;
    uint32_t *nb;
    uint32_t bytes;

    mode.width = width;
    mode.height = height;
    mode.bpp = 32U;
    if (v7_ioctl(x11_fb_fd, REUNIX_FB_IOCTL_SET_MODE, &mode) < 0) {
        return -1;
    }
    if (v7_ioctl(x11_fb_fd, REUNIX_FB_IOCTL_GET_INFO, &fb_info) < 0)
        return -1;
    bytes = fb_info.width * fb_info.height * 4U;
    if (bytes != backbuf_bytes) {
        memset(&mreq, 0, sizeof(mreq));
        mreq.len = bytes;
        mreq.prot = V7_PROT_READ | V7_PROT_WRITE;
        mreq.flags = V7_MAP_PRIVATE | V7_MAP_ANON;
        mreq.fd = -1;
        nb = (uint32_t *)v7_mmap_raw(&mreq);
        if (nb == NULL || nb == (uint32_t *)(uint32_t)-1)
            return -1;
        if (backbuf != NULL)
            v7_munmap((uint32_t)(uintptr_t)backbuf, backbuf_bytes);
        backbuf = nb;
        backbuf_bytes = bytes;
    }
    x11_screen_width = fb_info.width;
    x11_screen_height = fb_info.height;
    if (x11_pointer_x >= (int32_t)fb_info.width)
        x11_pointer_x = (int32_t)fb_info.width - 1;
    if (x11_pointer_y >= (int32_t)fb_info.height)
        x11_pointer_y = (int32_t)fb_info.height - 1;
    return 0;
}
