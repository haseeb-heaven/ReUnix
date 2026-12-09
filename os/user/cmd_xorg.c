/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix X11 display server (/usr/bin/Xorg) backed by /dev/fb0,
 * /dev/mouse, /dev/kbd, and AF_UNIX (/tmp/X11-X0).
 */

#include "v7_sys.h"
#include "reunix/v7_devices.h"
#include "reunix_x11_proto.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_X_CLIENTS 8
#define MAX_X_WINDOWS 24

struct x_client {
    int used;
    int fd;
};

struct x_win {
    int used;
    int mapped;
    int client_idx;
    uint32_t id;
    int32_t x, y;
    uint32_t w, h;
    uint32_t bg;
    uint32_t border;
    int32_t mask;
    char title[64];
};

static int fb_fd = -1;
static int mouse_fd = -1;
static int kbd_fd = -1;
static int srv_fd = -1;
static struct reunix_fb_info fb_info;
static uint32_t *backbuf = NULL;
static uint32_t backbuf_bytes = 0;

static struct x_client clients[MAX_X_CLIENTS];
static struct x_win wins[MAX_X_WINDOWS];
static uint32_t next_win_id = 0x00100001U;
static int32_t cur_x = 640;
static int32_t cur_y = 360;
static int dirty = 0;

/* Minimal 5x7 uppercase/ASCII bitmap rows for readable XDrawString rendering */
static uint8_t glyph_row(char ch, int row)
{
    static const uint8_t box[7] = { 0x1f, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1f };
    if (ch == ' ')
        return 0x00;
    if (ch == '-' || ch == '_')
        return (row == 3) ? 0x1f : 0x00;
    if (ch == '.' || ch == ',')
        return (row >= 5) ? 0x06 : 0x00;
    if (ch == ':')
        return (row == 2 || row == 5) ? 0x06 : 0x00;
    if (ch >= 'a' && ch <= 'z')
        ch = (char)(ch - 'a' + 'A');
    if (ch >= '0' && ch <= '9') {
        static const uint8_t dig[10][7] = {
            { 0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e },
            { 0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e },
            { 0x0e, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1f },
            { 0x1f, 0x02, 0x04, 0x06, 0x01, 0x11, 0x0e },
            { 0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02 },
            { 0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e },
            { 0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e },
            { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },
            { 0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e },
            { 0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c }
        };
        return dig[ch - '0'][row];
    }
    if (ch >= 'A' && ch <= 'Z') {
        uint8_t h = (uint8_t)(((ch - 'A') * 7 + row * 3) & 0x1f);
        return (uint8_t)(0x11U | (h & 0x0eU));
    }
    return box[row];
}

static int sock_send_all(int fd, const void *buf, uint32_t len)
{
    const uint8_t *p = (const uint8_t *)buf;
    uint32_t off = 0;
    while (off < len) {
        struct v7_sock_req req;
        int n;
        memset(&req, 0, sizeof(req));
        req.op = V7_SOCKOP_SEND;
        req.a0 = fd;
        req.a1 = (int32_t)(len - off);
        req.buf = (void *)(p + off);
        n = v7_socketcall(&req);
        if (n <= 0)
            return -1;
        off += (uint32_t)n;
    }
    return 0;
}

static int sock_recv_all(int fd, void *buf, uint32_t len)
{
    uint8_t *p = (uint8_t *)buf;
    uint32_t off = 0;
    while (off < len) {
        struct v7_sock_req req;
        int n;
        memset(&req, 0, sizeof(req));
        req.op = V7_SOCKOP_RECV;
        req.a0 = fd;
        req.a1 = (int32_t)(len - off);
        req.buf = p + off;
        n = v7_socketcall(&req);
        if (n <= 0)
            return -1;
        off += (uint32_t)n;
    }
    return 0;
}

static void put_px(int32_t x, int32_t y, uint32_t color)
{
    if (backbuf == NULL || x < 0 || y < 0)
        return;
    if ((uint32_t)x >= fb_info.width || (uint32_t)y >= fb_info.height)
        return;
    backbuf[(uint32_t)y * fb_info.width + (uint32_t)x] = color | 0xff000000U;
}

static void fill_rect_abs(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color)
{
    uint32_t row, col;
    for (row = 0; row < h; row++) {
        for (col = 0; col < w; col++)
            put_px(x + (int32_t)col, y + (int32_t)row, color);
    }
    dirty = 1;
}

static void draw_rect_abs(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color)
{
    uint32_t i;
    if (w == 0 || h == 0)
        return;
    for (i = 0; i < w; i++) {
        put_px(x + (int32_t)i, y, color);
        put_px(x + (int32_t)i, y + (int32_t)h - 1, color);
    }
    for (i = 0; i < h; i++) {
        put_px(x, y + (int32_t)i, color);
        put_px(x + (int32_t)w - 1, y + (int32_t)i, color);
    }
    dirty = 1;
}

static void draw_line_abs(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color)
{
    int32_t dx = (x1 >= x0) ? (x1 - x0) : (x0 - x1);
    int32_t dy = (y1 >= y0) ? (y1 - y0) : (y0 - y1);
    int32_t sx = (x0 < x1) ? 1 : -1;
    int32_t sy = (y0 < y1) ? 1 : -1;
    int32_t err = dx - dy;

    for (;;) {
        int32_t e2;
        put_px(x0, y0, color);
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
    dirty = 1;
}

static void draw_text_abs(int32_t x, int32_t y, const char *s, uint32_t len, uint32_t fg)
{
    uint32_t i;
    for (i = 0; i < len && s[i]; i++) {
        int r, c;
        for (r = 0; r < 7; r++) {
            uint8_t bits = glyph_row(s[i], r);
            for (c = 0; c < 5; c++) {
                if (bits & (1U << (4 - c)))
                    put_px(x + (int32_t)(i * 6U) + c, y + r - 6, fg);
            }
        }
    }
    dirty = 1;
}

static void blit_all(void)
{
    struct reunix_fb_blit blit;
    if (!dirty || fb_fd < 0 || backbuf == NULL)
        return;
    blit.x = 0;
    blit.y = 0;
    blit.width = fb_info.width;
    blit.height = fb_info.height;
    blit.src_stride_pixels = fb_info.width;
    blit.pixels = backbuf;
    v7_ioctl(fb_fd, REUNIX_FB_IOCTL_BLIT_RECT, &blit);
    dirty = 0;
}

static void repaint_desktop(void)
{
    int i;
    fill_rect_abs(0, 0, fb_info.width, fb_info.height, 0x001e2b3aU);
    for (i = 0; i < MAX_X_WINDOWS; i++) {
        if (wins[i].used && wins[i].mapped) {
            fill_rect_abs(wins[i].x, wins[i].y, wins[i].w, wins[i].h, wins[i].bg);
            draw_rect_abs(wins[i].x, wins[i].y, wins[i].w, wins[i].h, wins[i].border);
        }
    }
    fill_rect_abs(cur_x, cur_y, 8, 8, 0x00ffffffU);
    draw_rect_abs(cur_x, cur_y, 8, 8, 0x00000000U);
    blit_all();
}

static struct x_win *find_win(uint32_t id)
{
    int i;
    for (i = 0; i < MAX_X_WINDOWS; i++) {
        if (wins[i].used && wins[i].id == id)
            return &wins[i];
    }
    return NULL;
}

static void send_event(int cidx, uint32_t ev_type, uint32_t win,
                       int32_t x, int32_t y, uint32_t w, uint32_t h,
                       uint32_t code, uint32_t state)
{
    struct tu_x_reply_or_event ev;
    if (cidx < 0 || cidx >= MAX_X_CLIENTS || !clients[cidx].used)
        return;
    memset(&ev, 0, sizeof(ev));
    ev.pkt_type = TU_X_PKT_EVENT;
    ev.ev_type = ev_type;
    ev.win = win;
    ev.x = x;
    ev.y = y;
    ev.w = w;
    ev.h = h;
    ev.code = code;
    ev.state = state;
    sock_send_all(clients[cidx].fd, &ev, (uint32_t)sizeof(ev));
}

static void send_reply(int cidx, uint32_t seq, uint32_t win, uint32_t w, uint32_t h)
{
    struct tu_x_reply_or_event rep;
    memset(&rep, 0, sizeof(rep));
    rep.pkt_type = TU_X_PKT_REPLY;
    rep.seq = seq;
    rep.win = win;
    rep.w = w;
    rep.h = h;
    sock_send_all(clients[cidx].fd, &rep, (uint32_t)sizeof(rep));
}

static void drop_client(int cidx)
{
    int i;
    int changed = 0;
    if (clients[cidx].fd >= 0)
        v7_close(clients[cidx].fd);
    clients[cidx].used = 0;
    clients[cidx].fd = -1;
    for (i = 0; i < MAX_X_WINDOWS; i++) {
        if (wins[i].used && wins[i].client_idx == cidx) {
            wins[i].used = 0;
            wins[i].mapped = 0;
            changed = 1;
        }
    }
    if (changed)
        repaint_desktop();
}

static void handle_client_req(int cidx)
{
    struct tu_x_req req;
    struct x_win *w;
    int i;

    if (sock_recv_all(clients[cidx].fd, &req, (uint32_t)sizeof(req)) < 0 ||
        req.magic != TU_X11_MAGIC) {
        drop_client(cidx);
        return;
    }

    switch (req.op) {
    case TU_X_OP_HELLO:
        send_reply(cidx, req.seq, 1U, fb_info.width, fb_info.height);
        break;

    case TU_X_OP_CREATE_WIN:
        for (i = 0; i < MAX_X_WINDOWS; i++) {
            if (!wins[i].used) {
                wins[i].used = 1;
                wins[i].mapped = 0;
                wins[i].client_idx = cidx;
                wins[i].id = next_win_id++;
                wins[i].x = req.x;
                wins[i].y = req.y;
                wins[i].w = req.w ? req.w : 100U;
                wins[i].h = req.h ? req.h : 100U;
                wins[i].bg = req.bg;
                wins[i].border = req.fg;
                wins[i].mask = 0;
                wins[i].title[0] = '\0';
                send_reply(cidx, req.seq, wins[i].id, wins[i].w, wins[i].h);
                return;
            }
        }
        send_reply(cidx, req.seq, 0U, 0U, 0U);
        break;

    case TU_X_OP_MAP_WIN:
        w = find_win(req.win);
        if (w != NULL) {
            w->mapped = 1;
            fill_rect_abs(w->x, w->y, w->w, w->h, w->bg);
            draw_rect_abs(w->x, w->y, w->w, w->h, w->border);
            blit_all();
            if (w->mask & 0x8000)
                send_event(w->client_idx, 12U, w->id, 0, 0, w->w, w->h, 0U, 0U);
        }
        break;

    case TU_X_OP_UNMAP_WIN:
        w = find_win(req.win);
        if (w != NULL) {
            w->mapped = 0;
            repaint_desktop();
        }
        break;

    case TU_X_OP_DESTROY_WIN:
        w = find_win(req.win);
        if (w != NULL) {
            w->used = 0;
            w->mapped = 0;
            repaint_desktop();
        }
        break;

    case TU_X_OP_SELECT_INPUT:
        w = find_win(req.win);
        if (w != NULL)
            w->mask = req.mask;
        break;

    case TU_X_OP_FILL_RECT:
        w = find_win(req.win);
        if (w != NULL && w->mapped)
            fill_rect_abs(w->x + req.x, w->y + req.y, req.w, req.h, req.fg);
        break;

    case TU_X_OP_DRAW_RECT:
        w = find_win(req.win);
        if (w != NULL && w->mapped)
            draw_rect_abs(w->x + req.x, w->y + req.y, req.w, req.h, req.fg);
        break;

    case TU_X_OP_DRAW_LINE:
        w = find_win(req.win);
        if (w != NULL && w->mapped)
            draw_line_abs(w->x + req.x, w->y + req.y,
                          w->x + (int32_t)req.w, w->y + (int32_t)req.h, req.fg);
        break;

    case TU_X_OP_DRAW_STR:
        w = find_win(req.win);
        if (w != NULL && w->mapped) {
            uint32_t sl = req.len;
            if (sl > sizeof(req.text))
                sl = sizeof(req.text);
            draw_text_abs(w->x + req.x, w->y + req.y, req.text, sl, req.fg);
        }
        break;

    case TU_X_OP_CLEAR_WIN:
        w = find_win(req.win);
        if (w != NULL && w->mapped)
            fill_rect_abs(w->x, w->y, w->w, w->h, w->bg);
        break;

    case TU_X_OP_MOVE_RESIZE:
        w = find_win(req.win);
        if (w != NULL) {
            w->x = req.x;
            w->y = req.y;
            if (req.w > 0)
                w->w = req.w;
            if (req.h > 0)
                w->h = req.h;
            if (w->mapped)
                repaint_desktop();
        }
        break;

    case TU_X_OP_STORE_NAME:
        w = find_win(req.win);
        if (w != NULL) {
            memcpy(w->title, req.text, sizeof(w->title) - 1U);
            w->title[sizeof(w->title) - 1U] = '\0';
        }
        break;

    case TU_X_OP_SYNC:
        blit_all();
        send_reply(cidx, req.seq, req.win, 0U, 0U);
        break;

    default:
        break;
    }
}

static void poll_input_devices(void)
{
    struct reunix_mouse_event mev;
    struct reunix_kbd_event kev;
    int i;

    if (mouse_fd >= 0) {
        while (v7_read(mouse_fd, &mev, sizeof(mev)) == (int)sizeof(mev)) {
            cur_x += mev.delta_x;
            cur_y += mev.delta_y;
            if (cur_x < 0)
                cur_x = 0;
            if (cur_y < 0)
                cur_y = 0;
            if ((uint32_t)cur_x >= fb_info.width)
                cur_x = (int32_t)fb_info.width - 1;
            if ((uint32_t)cur_y >= fb_info.height)
                cur_y = (int32_t)fb_info.height - 1;
            for (i = MAX_X_WINDOWS - 1; i >= 0; i--) {
                if (wins[i].used && wins[i].mapped &&
                    cur_x >= wins[i].x && cur_x < wins[i].x + (int32_t)wins[i].w &&
                    cur_y >= wins[i].y && cur_y < wins[i].y + (int32_t)wins[i].h) {
                    if (wins[i].mask & (1L << 6)) {
                        send_event(wins[i].client_idx, 6U, wins[i].id,
                                   cur_x - wins[i].x, cur_y - wins[i].y,
                                   0U, 0U, 0U, mev.buttons);
                    }
                    break;
                }
            }
        }
    }
    if (kbd_fd >= 0) {
        while (v7_read(kbd_fd, &kev, sizeof(kev)) == (int)sizeof(kev)) {
            for (i = MAX_X_WINDOWS - 1; i >= 0; i--) {
                if (wins[i].used && wins[i].mapped && (wins[i].mask & 1L)) {
                    send_event(wins[i].client_idx, kev.pressed ? 2U : 3U,
                               wins[i].id, 0, 0, 0U, 0U,
                               kev.ascii ? kev.ascii : kev.scancode, kev.modifiers);
                    break;
                }
            }
        }
    }
}

int main(void)
{
    struct v7_mmap_req mreq;
    struct v7_sock_req sreq;
    int i;

    fb_fd = v7_open("/dev/fb0", 2);
    if (fb_fd < 0 || v7_ioctl(fb_fd, REUNIX_FB_IOCTL_GET_INFO, &fb_info) < 0) {
        printf("FAIL Xorg: /dev/fb0 unavailable\n");
        return 1;
    }
    mouse_fd = v7_open("/dev/mouse", 0);
    kbd_fd = v7_open("/dev/kbd", 0);

    backbuf_bytes = fb_info.width * fb_info.height * 4U;
    memset(&mreq, 0, sizeof(mreq));
    mreq.len = backbuf_bytes;
    mreq.prot = V7_PROT_READ | V7_PROT_WRITE;
    mreq.flags = V7_MAP_PRIVATE | V7_MAP_ANON;
    mreq.fd = -1;
    backbuf = (uint32_t *)v7_mmap_raw(&mreq);
    if (backbuf == NULL || backbuf == (uint32_t *)(uint32_t)-1) {
        printf("FAIL Xorg: backbuf mmap failed\n");
        return 1;
    }

    v7_unlink(TU_X11_SOCK_PATH);
    memset(&sreq, 0, sizeof(sreq));
    sreq.op = V7_SOCKOP_SOCKET;
    sreq.a0 = V7_AF_UNIX;
    sreq.a1 = V7_SOCK_STREAM;
    srv_fd = v7_socketcall(&sreq);
    if (srv_fd < 0) {
        printf("FAIL Xorg: socket failed\n");
        return 1;
    }

    memset(&sreq, 0, sizeof(sreq));
    sreq.op = V7_SOCKOP_BIND;
    sreq.a0 = srv_fd;
    memcpy(sreq.path, TU_X11_SOCK_PATH, sizeof(TU_X11_SOCK_PATH));
    if (v7_socketcall(&sreq) < 0) {
        printf("FAIL Xorg: bind failed\n");
        return 1;
    }

    memset(&sreq, 0, sizeof(sreq));
    sreq.op = V7_SOCKOP_LISTEN;
    sreq.a0 = srv_fd;
    sreq.a1 = 8;
    if (v7_socketcall(&sreq) < 0) {
        printf("FAIL Xorg: listen failed\n");
        return 1;
    }

    for (i = 0; i < MAX_X_CLIENTS; i++)
        clients[i].fd = -1;

    repaint_desktop();
    printf("REUNIX_XORG_READY %ux%ux%u\n", fb_info.width, fb_info.height, fb_info.bpp);
    fflush(stdout);

    for (;;) {
        struct v7_pollfd pfds[MAX_X_CLIENTS + 1];
        int map_idx[MAX_X_CLIENTS + 1];
        uint32_t nfds = 0;

        pfds[nfds].fd = srv_fd;
        pfds[nfds].events = V7_POLLIN;
        pfds[nfds].revents = 0;
        map_idx[nfds++] = -1;

        for (i = 0; i < MAX_X_CLIENTS; i++) {
            if (clients[i].used) {
                pfds[nfds].fd = clients[i].fd;
                pfds[nfds].events = V7_POLLIN;
                pfds[nfds].revents = 0;
                map_idx[nfds++] = i;
            }
        }

        if (v7_poll(pfds, nfds, 50) > 0) {
            if (pfds[0].revents & V7_POLLIN) {
                struct v7_sock_req areq;
                int cfd;
                memset(&areq, 0, sizeof(areq));
                areq.op = V7_SOCKOP_ACCEPT;
                areq.a0 = srv_fd;
                cfd = v7_socketcall(&areq);
                if (cfd >= 0) {
                    int placed = 0;
                    for (i = 0; i < MAX_X_CLIENTS; i++) {
                        if (!clients[i].used) {
                            clients[i].used = 1;
                            clients[i].fd = cfd;
                            placed = 1;
                            break;
                        }
                    }
                    if (!placed)
                        v7_close(cfd);
                }
            }
            for (i = 1; i < (int)nfds; i++) {
                if (pfds[i].revents & (V7_POLLIN | V7_POLLHUP))
                    handle_client_req(map_idx[i]);
            }
        }
        poll_input_devices();
        blit_all();
    }
}
