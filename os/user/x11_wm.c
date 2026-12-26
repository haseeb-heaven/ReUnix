/* ReUnix project code; not part of original Research Unix V7.
 * Window tree, built-in ICCCM-style window manager (decorations, focus,
 * stacking, workspaces, move/resize, close button) and PS/2 input translation
 * for the ReUnix X11 display server. */

#include "x11_internal.h"

static uint32_t z_counter = 10U;
static uint32_t frame_id_counter = 0U;
static int drag_mode = 0;
static uint32_t drag_frame_id = 0U;
static uint32_t button_target = 0U;
static uint32_t hover_window = 0U;
static int drag_off_x = 0;
static int drag_off_y = 0;
static int32_t drag_last_x = 0;
static int32_t drag_last_y = 0;
static uint32_t mouse_prev_buttons = 0U;

uint32_t x11_now_sec(void)
{
    int32_t t = v7_time(NULL);
    return (t > 0) ? (uint32_t)t : 0U;
}

static void sock_send_all(int fd, const void *buf, uint32_t len)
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
            return;
        off += (uint32_t)n;
    }
}

void x11_send_event_to_client(int client, const uint8_t ev[32])
{
    if (client < 0 || client >= X11_MAX_CLIENTS ||
        !x11_clients[client].used || x11_clients[client].fd < 0)
        return;
    sock_send_all(x11_clients[client].fd, ev, 32U);
}

void x11_emit_event(uint32_t win_id, const uint8_t ev[32], uint32_t mask)
{
    struct x11_window *w;
    uint8_t out[32];
    if (win_id == X11_ROOT_WINDOW) {
        int i;
        for (i = 0; i < X11_MAX_CLIENTS; i++) {
            if (x11_clients[i].used && x11_clients[i].setup_done) {
                memcpy(out, ev, 32);
                xw_put16(out + 2, (uint16_t)x11_clients[i].seq);
                x11_send_event_to_client(i, out);
            }
        }
        return;
    }
    w = x11_window_at(win_id);
    if (w == NULL || w->client < 0 || w->client >= X11_MAX_CLIENTS)
        return;
    if (mask != 0U && (w->event_mask & mask) == 0U)
        return;
    memcpy(out, ev, 32);
    xw_put16(out + 2, (uint16_t)x11_clients[w->client].seq);
    x11_send_event_to_client(w->client, out);
}

void x11_send_error(int client, uint8_t code, uint16_t seq, uint32_t bad_value,
                    uint8_t major, uint16_t minor)
{
    uint8_t ev[32];
    if (client < 0 || client >= X11_MAX_CLIENTS || !x11_clients[client].used)
        return;
    memset(ev, 0, sizeof(ev));
    ev[0] = code;
    ev[1] = major;
    xw_put16(ev + 2, seq);
    xw_put32(ev + 4, bad_value);
    xw_put16(ev + 8, minor);
    ev[10] = major;
    x11_send_event_to_client(client, ev);
}

static struct x11_window *alloc_window_slot(void)
{
    int i;
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        if (!x11_windows[i].used) {
            memset(&x11_windows[i], 0, sizeof(x11_windows[i]));
            x11_windows[i].used = 1;
            x11_windows[i].client = -1;
            return &x11_windows[i];
        }
    }
    return NULL;
}

static uint32_t alloc_internal_id(void)
{
    for (;;) {
        uint32_t id = 0x00f00000U + (++frame_id_counter);
        if (x11_window_at(id) == NULL)
            return id;
    }
}

int x11_window_abs_xy(const struct x11_window *w, int *ax, int *ay)
{
    int x = 0, y = 0;
    const struct x11_window *cur = w;
    int guard = 0;
    while (cur != NULL && !cur->is_root && guard++ < 16) {
        x += cur->x;
        y += cur->y;
        if (cur->parent == X11_ROOT_WINDOW)
            break;
        cur = x11_window_at(cur->parent);
    }
    if (ax != NULL) *ax = x;
    if (ay != NULL) *ay = y;
    return 0;
}

int x11_client_area_origin(struct x11_window *w, int *ox, int *oy)
{
    return x11_window_abs_xy(w, ox, oy);
}

static void resize_pixels(struct x11_window *w, uint16_t nw, uint16_t nh)
{
    uint32_t *np = NULL;
    int mm = 0;
    uint32_t minw, minh, y;
    if (nw == w->w && nh == w->h)
        return;
    if (nw > 0U && nh > 0U)
        np = x11_alloc_pixels(nw, nh, &mm);
    if (np != NULL) {
        if (w->pixels != NULL && w->w > 0U && w->h > 0U) {
            minw = nw < w->w ? nw : w->w;
            minh = nh < w->h ? nh : w->h;
            for (y = 0U; y < minh; y++)
                memcpy(np + y * nw, w->pixels + y * w->w, minw * 4U);
        }
        x11_fill_rect_px(np, nw, nh, 0, 0, (int)nw, (int)nh,
                         w->has_bg ? w->bg_pixel : 0x00161b22U);
    }
    if (w->pixels != NULL)
        x11_free_pixels(w->pixels, w->w, w->h, w->pixels_mmapped);
    w->pixels = np;
    w->pixels_mmapped = mm;
    w->w = nw;
    w->h = nh;
}

static int parse_cw_values(struct x11_window *w, uint32_t mask, const uint8_t *v,
                           uint32_t avail, uint32_t *off_out)
{
    uint32_t off = 0;
#define NEED(n) do { if (off + (n) > avail) return -1; } while (0)
    if (mask & X11_CW_BACK_PIXMAP) { NEED(4); off += 4; }
    if (mask & X11_CW_BACK_PIXEL) {
        NEED(4);
        w->bg_pixel = xw_u32(v + off);
        w->has_bg = 1;
        off += 4;
    }
    if (mask & X11_CW_BORDER_PIXMAP) { NEED(4); off += 4; }
    if (mask & X11_CW_BORDER_PIXEL) {
        NEED(4);
        w->border_pixel = xw_u32(v + off);
        off += 4;
    }
    if (mask & X11_CW_BIT_GRAVITY) { NEED(4); off += 4; }
    if (mask & X11_CW_WIN_GRAVITY) { NEED(4); off += 4; }
    if (mask & X11_CW_BACKING_STORE) { NEED(4); off += 4; }
    if (mask & X11_CW_BACKING_PLANES) { NEED(4); off += 4; }
    if (mask & X11_CW_BACKING_PIXEL) { NEED(4); off += 4; }
    if (mask & X11_CW_OVERRIDE_REDIRECT) {
        NEED(4);
        w->override_redirect = xw_u32(v + off) != 0U;
        off += 4;
    }
    if (mask & X11_CW_SAVE_UNDER) { NEED(4); off += 4; }
    if (mask & X11_CW_EVENT_MASK) {
        NEED(4);
        w->event_mask = xw_u32(v + off);
        w->all_event_mask |= w->event_mask;
        off += 4;
    }
    if (mask & X11_CW_DONT_PROPAGATE) {
        NEED(4);
        w->do_not_propagate = xw_u32(v + off);
        off += 4;
    }
    if (mask & X11_CW_COLORMAP) {
        NEED(4);
        w->colormap = xw_u32(v + off);
        off += 4;
    }
    if (mask & X11_CW_CURSOR) { NEED(4); off += 4; }
#undef NEED
    if (off_out != NULL)
        *off_out = off;
    return 0;
}

int x11_apply_window_attrs(struct x11_window *w, uint32_t mask, const uint8_t *values)
{
    uint32_t old_bg = w->bg_pixel;
    int old_has = w->has_bg;
    if (parse_cw_values(w, mask, values, 128U, NULL) < 0)
        return -1;
    if (w->pixels != NULL && w->has_bg &&
        (mask & X11_CW_BACK_PIXEL) && (!old_has || old_bg != w->bg_pixel)) {
        x11_fill_rect_px(w->pixels, w->w, w->h, 0, 0, (int)w->w, (int)w->h, w->bg_pixel);
    }
    return 0;
}

static struct x11_window *create_frame_for(struct x11_window *cw)
{
    struct x11_window *fr = alloc_window_slot();
    if (fr == NULL)
        return NULL;
    fr->id = alloc_internal_id();
    fr->client = -1;
    fr->parent = X11_ROOT_WINDOW;
    fr->is_frame = 1;
    fr->client_win = cw->id;
    fr->x = cw->x;
    fr->y = cw->y;
    fr->w = (uint16_t)(cw->w + 2U * X11_FRAME_BORDER);
    fr->h = (uint16_t)(cw->h + X11_TITLE_H + X11_FRAME_BORDER);
    fr->mapped = 0;
    fr->workspace = x11_current_workspace;
    fr->z = (int)(++z_counter);
    cw->frame_id = fr->id;
    cw->parent = fr->id;
    cw->x = X11_FRAME_BORDER;
    cw->y = X11_TITLE_H;
    return fr;
}

struct x11_window *x11_create_window(int client, uint32_t id, uint32_t parent,
                                     int16_t x, int16_t y, uint16_t width, uint16_t height,
                                     uint16_t border_w, uint8_t depth, uint16_t wclass,
                                     uint32_t visual, uint32_t mask,
                                     const uint8_t *values)
{
    struct x11_window *win;
    struct x11_window *par;
    int mm = 0;

    (void)visual;
    if (id == 0U || id == X11_ROOT_WINDOW || x11_window_at(id) != NULL)
        return NULL;
    if (parent == X11_ROOT_WINDOW)
        par = x11_window_at(X11_ROOT_WINDOW);
    else
        par = x11_window_at(parent);
    if (par == NULL || width == 0U || height == 0U)
        return NULL;
    win = alloc_window_slot();
    if (win == NULL)
        return NULL;
    win->id = id;
    win->client = client;
    win->parent = parent;
    win->x = x;
    win->y = y;
    win->w = width;
    win->h = height;
    win->bw = border_w;
    win->depth = depth ? depth : 24U;
    win->class = (uint8_t)wclass;
    win->bg_pixel = 0x00161b22U;
    win->has_bg = 1;
    win->colormap = X11_DEFAULT_COLORMAP;
    win->z = (int)(++z_counter);
    win->workspace = x11_current_workspace;
    if (parse_cw_values(win, mask, values, 256U, NULL) < 0) {
        win->used = 0;
        return NULL;
    }
    win->pixels = x11_alloc_pixels(width, height, &mm);
    win->pixels_mmapped = mm;
    if (win->pixels != NULL)
        x11_fill_rect_px(win->pixels, width, height, 0, 0, width, height, win->bg_pixel);
    if (parent == X11_ROOT_WINDOW && !win->override_redirect) {
        if (create_frame_for(win) == NULL) {
            x11_free_pixels(win->pixels, win->w, win->h, win->pixels_mmapped);
            win->used = 0;
            return NULL;
        }
    }
    return win;
}

void x11_send_configure_notify(struct x11_window *w)
{
    uint8_t ev[32];
    int ax = 0, ay = 0;
    if (w == NULL)
        return;
    x11_window_abs_xy(w, &ax, &ay);
    memset(ev, 0, sizeof(ev));
    ev[0] = X11_EV_CONFIGURE_NOTIFY;
    xw_put32(ev + 4, w->id);
    xw_put32(ev + 8, w->id);
    xw_put32(ev + 12, 0U);
    xw_put16(ev + 16, (uint16_t)(int16_t)ax);
    xw_put16(ev + 18, (uint16_t)(int16_t)ay);
    xw_put16(ev + 20, w->w);
    xw_put16(ev + 22, w->h);
    xw_put16(ev + 24, w->bw);
    ev[26] = w->override_redirect ? 1U : 0U;
    x11_emit_event(w->id, ev, X11_MASK_STRUCTURE_NOTIFY);
}

void x11_send_map_notify(struct x11_window *w, int synthetic)
{
    uint8_t ev[32];
    (void)synthetic;
    if (w == NULL)
        return;
    memset(ev, 0, sizeof(ev));
    ev[0] = X11_EV_MAP_NOTIFY;
    xw_put32(ev + 4, w->id);
    xw_put32(ev + 8, w->id);
    ev[12] = w->override_redirect ? 1U : 0U;
    x11_emit_event(w->id, ev, X11_MASK_STRUCTURE_NOTIFY);
}

static void send_expose(struct x11_window *w)
{
    uint8_t ev[32];
    if (w == NULL || !w->mapped)
        return;
    memset(ev, 0, sizeof(ev));
    ev[0] = X11_EV_EXPOSE;
    xw_put32(ev + 4, w->id);
    xw_put16(ev + 8, 0U);
    xw_put16(ev + 10, 0U);
    xw_put16(ev + 12, w->w);
    xw_put16(ev + 14, w->h);
    xw_put16(ev + 16, 0U);
    x11_emit_event(w->id, ev, X11_MASK_EXPOSURE);
}

void x11_mark_window_exposed(struct x11_window *w)
{
    send_expose(w);
}

int x11_configure_window(struct x11_window *w, uint32_t mask, const uint8_t *values)
{
    uint32_t off = 0;
    uint8_t *ev;
    int have_x = 0, have_y = 0, have_w = 0, have_h = 0;
    int16_t nx = w->x, ny = w->y;
    uint16_t nw = w->w, nh = w->h;
    struct x11_window *frame = NULL;

    if (mask & X11_CFG_X) { nx = xw_i16(values + off); off += 4; have_x = 1; }
    if (mask & X11_CFG_Y) { ny = xw_i16(values + off); off += 4; have_y = 1; }
    if (mask & X11_CFG_WIDTH) { nw = (uint16_t)xw_u32(values + off); off += 4; have_w = 1; }
    if (mask & X11_CFG_HEIGHT) { nh = (uint16_t)xw_u32(values + off); off += 4; have_h = 1; }
    if (mask & X11_CFG_BORDER_WIDTH) { w->bw = (uint16_t)xw_u32(values + off); off += 4; }
    if (mask & X11_CFG_SIBLING) { off += 4; }
    if (mask & X11_CFG_STACK_MODE) { off += 4; }

    if (w->frame_id != 0U) {
        frame = x11_window_at(w->frame_id);
        if (frame == NULL)
            return -1;
        if (have_x) frame->x = nx;
        if (have_y) frame->y = ny;
        if (have_w || have_h) {
            if (have_w && nw > 0U) w->w = nw;
            if (have_h && nh > 0U) w->h = nh;
            if (have_w || have_h) {
                uint16_t tw = w->w, th = w->h;
                resize_pixels(w, tw, th);
            }
            frame->w = (uint16_t)(w->w + 2U * X11_FRAME_BORDER);
            frame->h = (uint16_t)(w->h + X11_TITLE_H + X11_FRAME_BORDER);
        }
        if (mask & (X11_CFG_SIBLING | X11_CFG_STACK_MODE))
            x11_raise_window(frame);
        x11_send_configure_notify(w);
        if (w->mapped && (have_w || have_h))
            send_expose(w);
        return 0;
    }

    if (have_x) w->x = nx;
    if (have_y) w->y = ny;
    if ((have_w || have_h) && (nw > 0U && nh > 0U)) {
        resize_pixels(w, nw, nh);
    }
    if (mask & (X11_CFG_SIBLING | X11_CFG_STACK_MODE))
        x11_raise_window(w);
    x11_send_configure_notify(w);
    if (w->mapped && (have_w || have_h))
        send_expose(w);
    ev = NULL;
    (void)ev;
    return 0;
}

void x11_raise_window(struct x11_window *w)
{
    if (w == NULL)
        return;
    if (w->frame_id != 0U) {
        struct x11_window *fr = x11_window_at(w->frame_id);
        if (fr != NULL)
            fr->z = (int)(++z_counter);
    }
    w->z = (int)(++z_counter);
}

void x11_focus_set(uint32_t win_id, int notify)
{
    struct x11_window *oldw;
    struct x11_window *nw;
    uint32_t old = x11_focus_window;

    if (win_id == old)
        return;
    oldw = x11_window_at(old);
    if (notify && oldw != NULL && old != 0U) {
        uint8_t ev[32];
        memset(ev, 0, sizeof(ev));
        ev[0] = X11_EV_FOCUS_OUT;
        ev[1] = 0;
        xw_put32(ev + 4, oldw->id);
        ev[8] = 0;
        x11_emit_event(oldw->id, ev, X11_MASK_FOCUS_CHANGE);
    }
    x11_focus_window = win_id;
    nw = x11_window_at(win_id);
    if (notify && nw != NULL) {
        uint8_t ev[32];
        memset(ev, 0, sizeof(ev));
        ev[0] = X11_EV_FOCUS_IN;
        ev[1] = 0;
        xw_put32(ev + 4, nw->id);
        ev[8] = 0;
        x11_emit_event(nw->id, ev, X11_MASK_FOCUS_CHANGE);
    }
}

void x11_map_window(struct x11_window *w)
{
    struct x11_window *frame;
    if (w == NULL || w->is_root)
        return;
    if (w->frame_id != 0U) {
        frame = x11_window_at(w->frame_id);
        if (frame == NULL)
            return;
        w->mapped = 1;
        frame->mapped = 1;
        frame->workspace = x11_current_workspace;
        frame->minimized = 0;
        frame->z = (int)(++z_counter);
        x11_send_map_notify(w, 0);
        send_expose(w);
        x11_focus_set(w->id, 1);
        return;
    }
    w->mapped = 1;
    w->z = (int)(++z_counter);
    x11_send_map_notify(w, 0);
    send_expose(w);
    if (!w->override_redirect)
        x11_focus_set(w->id, 1);
}

static void focus_after_unmap(struct x11_window *gone)
{
    int i;
    struct x11_window *best = NULL;
    if (gone == NULL || gone->id != x11_focus_window)
        return;
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        struct x11_window *w = &x11_windows[i];
        if (!w->used || !w->mapped || w->is_root || w->is_frame)
            continue;
        if (w->frame_id != 0U) {
            struct x11_window *fr = x11_window_at(w->frame_id);
            if (fr == NULL || !fr->mapped || fr->minimized ||
                fr->workspace != x11_current_workspace)
                continue;
            if (best == NULL || (x11_window_at(best->frame_id) != NULL &&
                x11_window_at(best->frame_id)->z < fr->z))
                best = w;
        } else if (w->parent == X11_ROOT_WINDOW) {
            if (best == NULL || best->z < w->z)
                best = w;
        }
    }
    x11_focus_set(best != NULL ? best->id : 0U, 1);
}

void x11_unmap_window(struct x11_window *w)
{
    uint8_t ev[32];
    struct x11_window *frame;
    if (w == NULL || w->is_root)
        return;
    if (w->frame_id != 0U) {
        frame = x11_window_at(w->frame_id);
        if (frame != NULL)
            frame->mapped = 0;
    }
    w->mapped = 0;
    memset(ev, 0, sizeof(ev));
    ev[0] = X11_EV_UNMAP_NOTIFY;
    xw_put32(ev + 4, w->id);
    xw_put32(ev + 8, w->id);
    ev[12] = 0;
    x11_emit_event(w->id, ev, X11_MASK_STRUCTURE_NOTIFY);
    focus_after_unmap(w);
}

static void free_props(struct x11_window *w)
{
    int i;
    for (i = 0; i < X11_MAX_PROPS; i++) {
        if (w->props[i].used) {
            if (w->props[i].data != NULL)
                free(w->props[i].data);
            w->props[i].used = 0;
        }
    }
}

void x11_destroy_window(uint32_t id, int notify)
{
    struct x11_window *w;
    int i;

    if (id == X11_ROOT_WINDOW)
        return;
    w = x11_window_at(id);
    if (w == NULL)
        return;

    if (notify) {
        uint8_t ev[32];
        memset(ev, 0, sizeof(ev));
        ev[0] = X11_EV_DESTROY_NOTIFY;
        xw_put32(ev + 4, w->id);
        xw_put32(ev + 8, w->id);
        x11_emit_event(w->id, ev, X11_MASK_STRUCTURE_NOTIFY);
    }

    if (w->is_frame) {
        w->used = 0;
        return;
    }

    {
        uint32_t frame_id = w->frame_id;
        uint32_t my_id = w->id;
        focus_after_unmap(w);
        for (i = 0; i < X11_MAX_WINDOWS; i++) {
            struct x11_window *c = &x11_windows[i];
            if (c->used && c->parent == my_id) {
                if (c->pixels != NULL)
                    x11_free_pixels(c->pixels, c->w, c->h, c->pixels_mmapped);
                c->pixels = NULL;
                free_props(c);
                c->used = 0;
            }
        }
        if (w->pixels != NULL)
            x11_free_pixels(w->pixels, w->w, w->h, w->pixels_mmapped);
        w->pixels = NULL;
        free_props(w);
        w->used = 0;
        if (frame_id != 0U) {
            struct x11_window *fr = x11_window_at(frame_id);
            if (fr != NULL)
                fr->used = 0;
        }
    }
}

void x11_destroy_client_resources(int client)
{
    int i;
    uint8_t ev[32];

    for (i = 0; i < X11_MAX_CLIENTS; i++) {
        (void)ev;
    }
    for (i = 0; i < X11_MAX_SELECTIONS; i++) {
        if (x11_selections[i].used && x11_selections[i].owner_client == client) {
            x11_selections[i].used = 0;
            x11_selections[i].owner = 0U;
        }
    }
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        if (x11_windows[i].used && !x11_windows[i].is_frame &&
            x11_windows[i].client == client) {
            x11_destroy_window(x11_windows[i].id, 0);
        }
    }
    for (i = 0; i < X11_MAX_PIXMAPS; i++) {
        if (x11_pixmaps[i].used && x11_pixmaps[i].client == client) {
            if (x11_pixmaps[i].pixels != NULL)
                x11_free_pixels(x11_pixmaps[i].pixels, x11_pixmaps[i].w,
                                x11_pixmaps[i].h, x11_pixmaps[i].pixels_mmapped);
            x11_pixmaps[i].used = 0;
        }
    }
    for (i = 0; i < X11_MAX_GCS; i++) {
        if (x11_gcs[i].used && x11_gcs[i].client == client)
            x11_gcs[i].used = 0;
    }
    if (hover_window != 0U && x11_window_at(hover_window) == NULL)
        hover_window = 0U;
    if (button_target != 0U && x11_window_at(button_target) == NULL)
        button_target = 0U;
}

void x11_switch_workspace(int ws)
{
    int i;
    if (ws < 1 || ws > X11_WORKSPACES || ws == x11_current_workspace)
        return;
    x11_current_workspace = ws;
    drag_mode = 0;
    printf("REUNIX_X11_WORKSPACE %d\n", ws);
    fflush(stdout);
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        struct x11_window *w = &x11_windows[i];
        if (w->used && w->is_frame && w->mapped && !w->minimized && w->workspace == ws) {
            struct x11_window *cw = x11_window_at(w->client_win);
            if (cw != NULL)
                send_expose(cw);
        }
    }
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        struct x11_window *w = &x11_windows[i];
        if (w->used && w->is_frame && w->mapped && !w->minimized && w->workspace == ws) {
            x11_focus_set(w->client_win, 1);
            break;
        }
    }
}

static int in_rect(int px, int py, int x, int y, int w, int h)
{
    return px >= x && py >= y && px < x + w && py < y + h;
}

static int top_hit(int px, int py, int *region, int *lx, int *ly,
                   struct x11_window **content_out)
{
    int i;
    int best = -1, best_z = -1;
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        struct x11_window *w = &x11_windows[i];
        if (!w->used || !w->mapped || w->is_root)
            continue;
        if (w->is_frame) {
            if (w->workspace != x11_current_workspace || w->minimized)
                continue;
            if (in_rect(px, py, w->x, w->y, w->w, w->h) && w->z > best_z) {
                best = i;
                best_z = w->z;
            }
        } else if (w->parent == X11_ROOT_WINDOW && w->frame_id == 0U) {
            int ax, ay;
            x11_window_abs_xy(w, &ax, &ay);
            if (in_rect(px, py, ax, ay, w->w, w->h) && w->z > best_z) {
                best = i;
                best_z = w->z;
            }
        }
    }
    if (best < 0)
        return 0;
    {
        struct x11_window *w = &x11_windows[best];
        if (w->is_frame) {
            struct x11_window *cw = x11_window_at(w->client_win);
            int fx = w->x, fy = w->y;
            int bx;
            if (py < fy + X11_TITLE_H) {
                bx = fx + w->w - X11_FRAME_BORDER - X11_BTN_SIZE - 3;
                if (in_rect(px, py, bx, fy + 3, X11_BTN_SIZE, X11_BTN_SIZE)) {
                    *region = 3;
                    *content_out = cw;
                    return 1;
                }
                bx -= (X11_BTN_SIZE + 3);
                if (in_rect(px, py, bx, fy + 3, X11_BTN_SIZE, X11_BTN_SIZE)) {
                    *region = 4;
                    *content_out = cw;
                    return 1;
                }
                bx -= (X11_BTN_SIZE + 3);
                if (in_rect(px, py, bx, fy + 3, X11_BTN_SIZE, X11_BTN_SIZE)) {
                    *region = 5;
                    *content_out = cw;
                    return 1;
                }
                *region = 2;
                *content_out = cw;
                return 1;
            }
            if (cw != NULL && cw->mapped &&
                in_rect(px, py, fx + X11_FRAME_BORDER, fy + X11_TITLE_H,
                        w->w - 2 * X11_FRAME_BORDER, w->h - X11_TITLE_H - X11_FRAME_BORDER)) {
                int tx = px - (fx + X11_FRAME_BORDER);
                int ty = py - (fy + X11_TITLE_H);
                if (cw->n_shape_bounding > 0 &&
                    !x11_shape_contains(cw, cw->shape_bounding, cw->n_shape_bounding, tx, ty)) {
                    *region = 0;
                    *content_out = NULL;
                    return 0;
                }
                *region = 7;
                *lx = tx;
                *ly = ty;
                *content_out = cw;
                return 1;
            }
            *region = 6;
            *content_out = cw;
            return 1;
        }
        {
            int ax, ay;
            x11_window_abs_xy(w, &ax, &ay);
            *lx = px - ax;
            *ly = py - ay;
            if (w->n_shape_bounding > 0 &&
                !x11_shape_contains(w, w->shape_bounding, w->n_shape_bounding, *lx, *ly)) {
                *region = 0;
                *content_out = NULL;
                return 0;
            }
            *region = 8;
            *content_out = w;
            return 1;
        }
    }
}

static int mouse_to_xbutton(unsigned int bit)
{
    if (bit == 0U) return 1;
    if (bit == 1U) return 3;
    if (bit == 2U) return 2;
    return 0;
}

static void emit_pointer_event(uint32_t win_id, uint8_t type, uint8_t detail,
                               int32_t px, int32_t py, int ex, int ey, uint16_t state)
{
    uint8_t ev[32];
    memset(ev, 0, sizeof(ev));
    ev[0] = type;
    ev[1] = detail;
    xw_put32(ev + 4, x11_time_now * 1000U);
    xw_put32(ev + 8, X11_ROOT_WINDOW);
    xw_put32(ev + 12, win_id);
    xw_put32(ev + 16, 0U);
    xw_put16(ev + 20, (uint16_t)(int16_t)px);
    xw_put16(ev + 22, (uint16_t)(int16_t)py);
    xw_put16(ev + 24, (uint16_t)(int16_t)ex);
    xw_put16(ev + 26, (uint16_t)(int16_t)ey);
    xw_put16(ev + 28, state);
    ev[30] = 1U;
    x11_emit_event(win_id, ev, 0U);
}

static void emit_crossing(uint8_t type, uint32_t win_id, int ex, int ey)
{
    uint8_t ev[32];
    uint32_t mask = (type == X11_EV_ENTER_NOTIFY) ? X11_MASK_ENTER_WINDOW : X11_MASK_LEAVE_WINDOW;
    memset(ev, 0, sizeof(ev));
    ev[0] = type;
    ev[1] = 0;
    xw_put32(ev + 4, x11_time_now * 1000U);
    xw_put32(ev + 8, X11_ROOT_WINDOW);
    xw_put32(ev + 12, win_id);
    xw_put32(ev + 16, 0U);
    xw_put16(ev + 20, (uint16_t)(int16_t)x11_pointer_x);
    xw_put16(ev + 22, (uint16_t)(int16_t)x11_pointer_y);
    xw_put16(ev + 24, (uint16_t)(int16_t)ex);
    xw_put16(ev + 26, (uint16_t)(int16_t)ey);
    xw_put16(ev + 28, x11_mod_state);
    ev[30] = 0U;
    ev[31] = 1U;
    x11_emit_event(win_id, ev, mask);
}

static uint16_t pointer_event_state(void)
{
    uint16_t s = x11_mod_state;
    if (x11_buttons & 1U) s |= 0x0100U;
    if (x11_buttons & 2U) s |= 0x0200U;
    if (x11_buttons & 4U) s |= 0x0400U;
    return s;
}

void x11_close_managed_window(struct x11_window *frame)
{
    uint32_t content_id;
    struct x11_window *cw;
    uint32_t protocols_atom, delete_atom;
    struct x11_prop *p;

    if (frame == NULL)
        return;
    content_id = frame->is_frame ? frame->client_win : frame->id;
    cw = x11_window_at(content_id);
    if (cw == NULL)
        return;
    protocols_atom = x11_atom_intern("WM_PROTOCOLS", 1);
    delete_atom = x11_atom_intern("WM_DELETE_WINDOW", 1);
    p = x11_find_prop(cw->id, protocols_atom);
    if (p != NULL && p->format == 32U && p->nbytes >= 4U && delete_atom != 0U) {
        uint32_t k;
        for (k = 0; k + 4U <= p->nbytes; k += 4U) {
            if (xw_u32(p->data + k) == delete_atom) {
                uint8_t ev[32];
                memset(ev, 0, sizeof(ev));
                ev[0] = X11_EV_CLIENT_MESSAGE;
                ev[1] = 32U;
                xw_put32(ev + 4, cw->id);
                xw_put32(ev + 8, protocols_atom);
                xw_put32(ev + 12, delete_atom);
                xw_put32(ev + 16, x11_time_now * 1000U);
                x11_emit_event(cw->id, ev, 0U);
                return;
            }
        }
    }
    x11_destroy_window(cw->id, 1);
}

static void maximize_click(struct x11_window *frame)
{
    struct x11_window *cw;
    uint16_t panel_h;
    if (frame == NULL)
        return;
    cw = x11_window_at(frame->client_win);
    if (cw == NULL)
        return;
    if (!frame->maximized) {
        frame->save_x = frame->x;
        frame->save_y = frame->y;
        frame->save_w = frame->w;
        frame->save_h = frame->h;
        panel_h = X11_PANEL_H;
        frame->x = 0;
        frame->y = 0;
        frame->w = (uint16_t)x11_screen_width;
        frame->h = (uint16_t)(x11_screen_height - panel_h);
        resize_pixels(cw, (uint16_t)(frame->w - 2 * X11_FRAME_BORDER),
                      (uint16_t)(frame->h - X11_TITLE_H - X11_FRAME_BORDER));
        frame->maximized = 1;
    } else {
        frame->x = frame->save_x;
        frame->y = frame->save_y;
        frame->w = frame->save_w;
        frame->h = frame->save_h;
        resize_pixels(cw, (uint16_t)(frame->w - 2 * X11_FRAME_BORDER),
                      (uint16_t)(frame->h - X11_TITLE_H - X11_FRAME_BORDER));
        frame->maximized = 0;
    }
    x11_send_configure_notify(cw);
    send_expose(cw);
}

static void handle_button_press(int px, int py, uint32_t bit)
{
    int region = 0, lx = 0, ly = 0;
    struct x11_window *content = NULL;
    struct x11_window *top = NULL;
    int button = mouse_to_xbutton(bit);

    if (py >= (int)x11_screen_height - X11_PANEL_H) {
        x11_panel_click(px, py);
        return;
    }
    if (!top_hit(px, py, &region, &lx, &ly, &content))
        return;
    {
        int i;
        for (i = 0; i < X11_MAX_WINDOWS; i++) {
            struct x11_window *w = &x11_windows[i];
            if (!w->used || !w->mapped)
                continue;
            if ((w->is_frame && content != NULL && w->client_win == content->id) ||
                (w == content && !w->is_frame)) {
                top = w;
                break;
            }
        }
    }
    if (region == 3) {
        x11_close_managed_window(top);
        return;
    }
    if (region == 4) {
        maximize_click(top);
        return;
    }
    if (region == 5) {
        if (top != NULL) {
            top->minimized = 1;
            focus_after_unmap(content);
        }
        return;
    }
    if (region == 2 && top != NULL) {
        x11_focus_set(content != NULL ? content->id : 0U, 1);
        x11_raise_window(top);
        drag_mode = 1;
        drag_frame_id = top->id;
        drag_off_x = px - top->x;
        drag_off_y = py - top->y;
        return;
    }
    if (region == 6 && top != NULL) {
        x11_focus_set(content != NULL ? content->id : 0U, 1);
        x11_raise_window(top);
        drag_mode = 2;
        drag_frame_id = top->id;
        drag_last_x = px;
        drag_last_y = py;
        return;
    }
    if ((region == 7 || region == 8) && content != NULL) {
        x11_focus_set(content->id, 1);
        if (top != NULL && top->is_frame)
            x11_raise_window(top);
        button_target = content->id;
        drag_mode = 3;
        if (button != 0)
            emit_pointer_event(content->id, X11_EV_BUTTON_PRESS, (uint8_t)button,
                               px, py, lx, ly, pointer_event_state());
    }
}

static void handle_button_release(int px, int py, uint32_t bit)
{
    int button = mouse_to_xbutton(bit);
    if (drag_mode == 3 && button_target != 0U) {
        struct x11_window *cw = x11_window_at(button_target);
        int ox = 0, oy = 0;
        if (cw != NULL) {
            x11_client_area_origin(cw, &ox, &oy);
            emit_pointer_event(cw->id, X11_EV_BUTTON_RELEASE, (uint8_t)button,
                               px, py, px - ox, py - oy, pointer_event_state());
        }
    }
    drag_mode = 0;
    drag_frame_id = 0U;
    button_target = 0U;
}

static void handle_mouse_motion(int px, int py)
{
    struct x11_window *frame;
    if (drag_mode == 1 && drag_frame_id != 0U) {
        frame = x11_window_at(drag_frame_id);
        if (frame != NULL) {
            struct x11_window *cw = x11_window_at(frame->client_win);
            int nx = px - drag_off_x;
            int ny = py - drag_off_y;
            if (nx > (int)x11_screen_width - 40) nx = (int)x11_screen_width - 40;
            if (ny > (int)x11_screen_height - X11_PANEL_H - 24)
                ny = (int)x11_screen_height - X11_PANEL_H - 24;
            if (nx < -(int)frame->w + 40) nx = -(int)frame->w + 40;
            if (ny < 0) ny = 0;
            frame->x = (int16_t)nx;
            frame->y = (int16_t)ny;
            frame->maximized = 0;
            if (cw != NULL)
                x11_send_configure_notify(cw);
        }
        return;
    }
    if (drag_mode == 2 && drag_frame_id != 0U) {
        int dx = px - drag_last_x;
        int dy = py - drag_last_y;
        frame = x11_window_at(drag_frame_id);
        if (frame != NULL) {
            struct x11_window *cw = x11_window_at(frame->client_win);
            int nw = (int)frame->w + dx;
            int nh = (int)frame->h + dy;
            if (nw < 80) nw = 80;
            if (nh < 60) nh = 60;
            if (nw > (int)x11_screen_width) nw = (int)x11_screen_width;
            if (nh > (int)x11_screen_height - X11_PANEL_H)
                nh = (int)x11_screen_height - X11_PANEL_H;
            frame->w = (uint16_t)nw;
            frame->h = (uint16_t)nh;
            frame->maximized = 0;
            if (cw != NULL) {
                resize_pixels(cw, (uint16_t)(nw - 2 * X11_FRAME_BORDER),
                              (uint16_t)(nh - X11_TITLE_H - X11_FRAME_BORDER));
                x11_send_configure_notify(cw);
                send_expose(cw);
            }
            drag_last_x = px;
            drag_last_y = py;
        }
        return;
    }
    if (drag_mode == 3 && button_target != 0U) {
        struct x11_window *cw = x11_window_at(button_target);
        if (cw != NULL) {
            int ox = 0, oy = 0;
            x11_client_area_origin(cw, &ox, &oy);
            if (cw->event_mask & (X11_MASK_POINTER_MOTION | X11_MASK_BUTTON_MOTION))
                emit_pointer_event(cw->id, X11_EV_MOTION_NOTIFY, 0U, px, py,
                                   px - ox, py - oy, pointer_event_state());
        }
        return;
    }
    {
        int region = 0, lx = 0, ly = 0;
        struct x11_window *content = NULL;
        uint32_t new_hover = 0U;
        if (top_hit(px, py, &region, &lx, &ly, &content) &&
            (region == 7 || region == 8) && content != NULL)
            new_hover = content->id;
        if (new_hover != hover_window) {
            if (hover_window != 0U) {
                struct x11_window *oldw = x11_window_at(hover_window);
                if (oldw != NULL) {
                    int ox = 0, oy = 0;
                    x11_client_area_origin(oldw, &ox, &oy);
                    emit_crossing(X11_EV_LEAVE_NOTIFY, oldw->id, px - ox, py - oy);
                }
            }
            if (new_hover != 0U) {
                struct x11_window *nw = x11_window_at(new_hover);
                if (nw != NULL)
                    emit_crossing(X11_EV_ENTER_NOTIFY, nw->id, lx, ly);
            }
            hover_window = new_hover;
        }
        if (hover_window != 0U) {
            struct x11_window *hw = x11_window_at(hover_window);
            if (hw != NULL && (hw->event_mask & X11_MASK_POINTER_MOTION)) {
                int ox = 0, oy = 0;
                x11_client_area_origin(hw, &ox, &oy);
                emit_pointer_event(hw->id, X11_EV_MOTION_NOTIFY, 0U, px, py,
                                   px - ox, py - oy, pointer_event_state());
            }
        }
    }
}

static struct x11_window *focused_content(void)
{
    struct x11_window *w = x11_window_at(x11_focus_window);
    if (w == NULL || !w->mapped)
        return NULL;
    if (w->is_frame && w->client_win != 0U) {
        w = x11_window_at(w->client_win);
        if (w == NULL || !w->mapped)
            return NULL;
    }
    return w;
}

static void focus_next(void)
{
    int order[X11_MAX_WINDOWS];
    int n = 0, i, j, idx = -1;
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        struct x11_window *w = &x11_windows[i];
        if (!w->used || !w->mapped || w->is_root || w->is_frame)
            continue;
        if (w->frame_id != 0U) {
            struct x11_window *fr = x11_window_at(w->frame_id);
            if (fr == NULL || !fr->mapped || fr->minimized ||
                fr->workspace != x11_current_workspace)
                continue;
        } else if (w->parent != X11_ROOT_WINDOW) {
            continue;
        }
        order[n++] = i;
    }
    if (n == 0)
        return;
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            int zi = x11_windows[order[i]].z;
            int zj = x11_windows[order[j]].z;
            if (zi > zj) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }
    for (i = 0; i < n; i++) {
        if (x11_windows[order[i]].id == x11_focus_window) {
            idx = i;
            break;
        }
    }
    {
        int next = order[(idx + 1) % n];
        x11_focus_set(x11_windows[next].id, 1);
        x11_raise_window(&x11_windows[next]);
    }
}

static void handle_key(struct reunix_kbd_event *kev)
{
    int alt = (kev->modifiers & REUNIX_KBD_MOD_ALT) != 0;
    int ctrl = (kev->modifiers & REUNIX_KBD_MOD_CTRL) != 0;
    int shift = (kev->modifiers & REUNIX_KBD_MOD_SHIFT) != 0;
    uint16_t state = 0U;
    uint8_t scan = (uint8_t)(kev->scancode & 0x7fU);

    if (shift) state |= X11_STATE_SHIFT;
    if (ctrl) state |= X11_STATE_CONTROL;
    if (alt) state |= X11_STATE_MOD1;
    x11_mod_state = state;
    (void)0;

    if (kev->pressed) {
        if (alt && scan == 0x0fU) {
            focus_next();
            return;
        }
        if (alt && scan == 0x3eU) {
            struct x11_window *cw = focused_content();
            if (cw != NULL && cw->frame_id != 0U) {
                x11_close_managed_window(x11_window_at(cw->frame_id));
                return;
            }
        }
        if (ctrl && alt && scan == 0x4bU) {
            int ws = x11_current_workspace - 1;
            if (ws < 1) ws = X11_WORKSPACES;
            x11_switch_workspace(ws);
            return;
        }
        if (ctrl && alt && scan == 0x4dU) {
            int ws = x11_current_workspace + 1;
            if (ws > X11_WORKSPACES) ws = 1;
            x11_switch_workspace(ws);
            return;
        }
    }

    {
        struct x11_window *cw = focused_content();
        uint8_t ev[32];
        int ox = 0, oy = 0;
        uint8_t keycode;
        if (cw == NULL)
            return;
        keycode = (uint8_t)(scan + 8U);
        x11_client_area_origin(cw, &ox, &oy);
        memset(ev, 0, sizeof(ev));
        ev[0] = kev->pressed ? X11_EV_KEY_PRESS : X11_EV_KEY_RELEASE;
        ev[1] = keycode;
        xw_put32(ev + 4, x11_time_now * 1000U);
        xw_put32(ev + 8, X11_ROOT_WINDOW);
        xw_put32(ev + 12, cw->id);
        xw_put32(ev + 16, 0U);
        xw_put16(ev + 20, (uint16_t)(int16_t)x11_pointer_x);
        xw_put16(ev + 22, (uint16_t)(int16_t)x11_pointer_y);
        xw_put16(ev + 24, (uint16_t)(int16_t)(x11_pointer_x - ox));
        xw_put16(ev + 26, (uint16_t)(int16_t)(x11_pointer_y - oy));
        xw_put16(ev + 28, state);
        ev[30] = 1U;
        x11_emit_event(cw->id, ev,
                       kev->pressed ? X11_MASK_KEY_PRESS : X11_MASK_KEY_RELEASE);
    }
}

void x11_input_poll(void)
{
    struct reunix_mouse_event mev;
    struct reunix_kbd_event kev;

    x11_time_now = x11_now_sec();

    if (x11_mouse_fd >= 0) {
        while (v7_read(x11_mouse_fd, &mev, sizeof(mev)) == (int)sizeof(mev)) {
            int px = (int)x11_pointer_x + (int)mev.delta_x;
            int py = (int)x11_pointer_y + (int)mev.delta_y;
            uint32_t cur = (uint32_t)(mev.buttons & 7U);
            int bit;
            if (px < 0) px = 0;
            if (py < 0) py = 0;
            if (px >= (int)x11_screen_width) px = (int)x11_screen_width - 1;
            if (py >= (int)x11_screen_height) py = (int)x11_screen_height - 1;
            x11_pointer_x = px;
            x11_pointer_y = py;
            handle_mouse_motion(px, py);
            for (bit = 0; bit < 3; bit++) {
                uint32_t mask = 1U << (unsigned)bit;
                if ((cur & mask) && !(mouse_prev_buttons & mask)) {
                    x11_buttons |= mask;
                    handle_button_press(px, py, (uint32_t)bit);
                } else if (!(cur & mask) && (mouse_prev_buttons & mask)) {
                    handle_button_release(px, py, (uint32_t)bit);
                    x11_buttons &= ~mask;
                }
            }
            mouse_prev_buttons = cur;
        }
    }
    if (x11_kbd_fd >= 0) {
        while (v7_read(x11_kbd_fd, &kev, sizeof(kev)) == (int)sizeof(kev)) {
            handle_key(&kev);
        }
    }
}
