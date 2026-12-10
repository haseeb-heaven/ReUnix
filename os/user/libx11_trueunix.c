/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix libX11 client library communicating with /usr/bin/Xorg
 * over AF_UNIX (/tmp/X11-X0).
 */

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include "reunix_x11_proto.h"

#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define X_EV_QUEUE_CAP 64

struct _XGC {
    uint32_t fg;
    uint32_t bg;
    int line_width;
};

struct _XDisplay {
    int fd;
    uint32_t next_seq;
    int width;
    int height;
    struct tu_x_reply_or_event evq[X_EV_QUEUE_CAP];
    int ev_head;
    int ev_tail;
    int ev_count;
};

static int x_write_all(int fd, const void *buf, uint32_t len)
{
    const uint8_t *p = (const uint8_t *)buf;
    uint32_t off = 0;
    while (off < len) {
        ssize_t n = send(fd, p + off, len - off, 0);
        if (n <= 0)
            return -1;
        off += (uint32_t)n;
    }
    return 0;
}

static int x_read_all(int fd, void *buf, uint32_t len, int timeout_ms)
{
    uint8_t *p = (uint8_t *)buf;
    uint32_t off = 0;
    while (off < len) {
        struct pollfd pfd;
        ssize_t n;
        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        if (poll(&pfd, 1, timeout_ms) <= 0)
            return -1;
        n = recv(fd, p + off, len - off, 0);
        if (n <= 0)
            return -1;
        off += (uint32_t)n;
    }
    return 0;
}

static void push_ev(Display *d, const struct tu_x_reply_or_event *pkt)
{
    if (d->ev_count >= X_EV_QUEUE_CAP)
        return;
    d->evq[d->ev_tail] = *pkt;
    d->ev_tail = (d->ev_tail + 1) % X_EV_QUEUE_CAP;
    d->ev_count++;
}

static int wait_reply(Display *d, uint32_t seq, struct tu_x_reply_or_event *out)
{
    for (;;) {
        struct tu_x_reply_or_event pkt;
        if (x_read_all(d->fd, &pkt, (uint32_t)sizeof(pkt), 3000) < 0)
            return -1;
        if (pkt.pkt_type == TU_X_PKT_EVENT) {
            push_ev(d, &pkt);
            continue;
        }
        if (pkt.pkt_type == TU_X_PKT_REPLY && pkt.seq == seq) {
            if (out != NULL)
                *out = pkt;
            return 0;
        }
    }
}

static uint32_t send_req(Display *d, struct tu_x_req *req)
{
    req->magic = TU_X11_MAGIC;
    req->seq = d->next_seq++;
    x_write_all(d->fd, req, (uint32_t)sizeof(*req));
    return req->seq;
}

Display *XOpenDisplay(const char *display_name)
{
    struct sockaddr_un addr;
    struct tu_x_req req;
    struct tu_x_reply_or_event rep;
    Display *d;
    int fd;
    (void)display_name;

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0)
        return NULL;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, TU_X11_SOCK_PATH, sizeof(addr.sun_path) - 1U);
    if (connect(fd, (const struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return NULL;
    }
    d = (Display *)calloc(1, sizeof(Display));
    if (d == NULL) {
        close(fd);
        return NULL;
    }
    d->fd = fd;
    d->next_seq = 1U;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_HELLO;
    if (wait_reply(d, send_req(d, &req), &rep) < 0) {
        close(fd);
        free(d);
        return NULL;
    }
    d->width = (int)rep.w;
    d->height = (int)rep.h;
    return d;
}

int XCloseDisplay(Display *display)
{
    if (display == NULL)
        return 0;
    if (display->fd >= 0)
        close(display->fd);
    free(display);
    return 0;
}

int XDefaultScreen(Display *display) { (void)display; return 0; }
Window XRootWindow(Display *display, int screen_number) { (void)display; (void)screen_number; return 1UL; }
uint32_t XBlackPixel(Display *display, int screen_number) { (void)display; (void)screen_number; return 0x00000000U; }
uint32_t XWhitePixel(Display *display, int screen_number) { (void)display; (void)screen_number; return 0x00ffffffU; }
int XDisplayWidth(Display *display, int screen_number) { (void)screen_number; return display ? display->width : 0; }
int XDisplayHeight(Display *display, int screen_number) { (void)screen_number; return display ? display->height : 0; }

Window XCreateSimpleWindow(Display *display, Window parent,
                           int x, int y,
                           unsigned int width, unsigned int height,
                           unsigned int border_width,
                           uint32_t border, uint32_t background)
{
    struct tu_x_req req;
    struct tu_x_reply_or_event rep;
    (void)border_width;
    if (display == NULL)
        return None;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_CREATE_WIN;
    req.parent = (uint32_t)parent;
    req.x = (int32_t)x;
    req.y = (int32_t)y;
    req.w = (uint32_t)width;
    req.h = (uint32_t)height;
    req.fg = border;
    req.bg = background;
    if (wait_reply(display, send_req(display, &req), &rep) < 0)
        return None;
    return (Window)rep.win;
}

int XMapWindow(Display *display, Window w)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_MAP_WIN;
    req.win = (uint32_t)w;
    send_req(display, &req);
    return 0;
}

int XUnmapWindow(Display *display, Window w)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_UNMAP_WIN;
    req.win = (uint32_t)w;
    send_req(display, &req);
    return 0;
}

int XDestroyWindow(Display *display, Window w)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_DESTROY_WIN;
    req.win = (uint32_t)w;
    send_req(display, &req);
    return 0;
}

int XMoveWindow(Display *display, Window w, int x, int y)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_MOVE_RESIZE;
    req.win = (uint32_t)w;
    req.x = (int32_t)x;
    req.y = (int32_t)y;
    send_req(display, &req);
    return 0;
}

int XResizeWindow(Display *display, Window w, unsigned int width, unsigned int height)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_MOVE_RESIZE;
    req.win = (uint32_t)w;
    req.w = (uint32_t)width;
    req.h = (uint32_t)height;
    send_req(display, &req);
    return 0;
}

int XStoreName(Display *display, Window w, const char *window_name)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_STORE_NAME;
    req.win = (uint32_t)w;
    if (window_name)
        strncpy(req.text, window_name, sizeof(req.text) - 1U);
    send_req(display, &req);
    return 0;
}

int XSelectInput(Display *display, Window w, int32_t event_mask)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_SELECT_INPUT;
    req.win = (uint32_t)w;
    req.mask = event_mask;
    send_req(display, &req);
    return 0;
}

int XClearWindow(Display *display, Window w)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_CLEAR_WIN;
    req.win = (uint32_t)w;
    send_req(display, &req);
    return 0;
}

GC XCreateGC(Display *display, Drawable d, uint32_t valuemask, XGCValues *values)
{
    GC gc = (GC)calloc(1, sizeof(struct _XGC));
    (void)display;
    (void)d;
    (void)valuemask;
    if (gc == NULL)
        return NULL;
    gc->fg = values ? values->foreground : 0x00ffffffU;
    gc->bg = values ? values->background : 0x00000000U;
    gc->line_width = values ? values->line_width : 1;
    return gc;
}

int XFreeGC(Display *display, GC gc)
{
    (void)display;
    free(gc);
    return 0;
}

int XSetForeground(Display *display, GC gc, uint32_t foreground)
{
    (void)display;
    if (gc)
        gc->fg = foreground;
    return 0;
}

int XSetBackground(Display *display, GC gc, uint32_t background)
{
    (void)display;
    if (gc)
        gc->bg = background;
    return 0;
}

int XFillRectangle(Display *display, Drawable d, GC gc,
                   int x, int y, unsigned int width, unsigned int height)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_FILL_RECT;
    req.win = (uint32_t)d;
    req.x = (int32_t)x;
    req.y = (int32_t)y;
    req.w = (uint32_t)width;
    req.h = (uint32_t)height;
    req.fg = gc ? gc->fg : 0x00ffffffU;
    send_req(display, &req);
    return 0;
}

int XDrawRectangle(Display *display, Drawable d, GC gc,
                   int x, int y, unsigned int width, unsigned int height)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_DRAW_RECT;
    req.win = (uint32_t)d;
    req.x = (int32_t)x;
    req.y = (int32_t)y;
    req.w = (uint32_t)width;
    req.h = (uint32_t)height;
    req.fg = gc ? gc->fg : 0x00ffffffU;
    send_req(display, &req);
    return 0;
}

int XDrawLine(Display *display, Drawable d, GC gc,
              int x1, int y1, int x2, int y2)
{
    struct tu_x_req req;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_DRAW_LINE;
    req.win = (uint32_t)d;
    req.x = (int32_t)x1;
    req.y = (int32_t)y1;
    req.w = (uint32_t)x2;
    req.h = (uint32_t)y2;
    req.fg = gc ? gc->fg : 0x00ffffffU;
    send_req(display, &req);
    return 0;
}

int XDrawString(Display *display, Drawable d, GC gc,
                int x, int y, const char *string, int length)
{
    struct tu_x_req req;
    int n = length;
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_DRAW_STR;
    req.win = (uint32_t)d;
    req.x = (int32_t)x;
    req.y = (int32_t)y;
    req.fg = gc ? gc->fg : 0x00ffffffU;
    if (n > (int)sizeof(req.text) - 1)
        n = (int)sizeof(req.text) - 1;
    if (string && n > 0) {
        memcpy(req.text, string, (size_t)n);
        req.len = (uint32_t)n;
    }
    send_req(display, &req);
    return 0;
}

static void convert_ev(Display *d, const struct tu_x_reply_or_event *src, XEvent *dst)
{
    memset(dst, 0, sizeof(*dst));
    dst->type = (int)src->ev_type;
    dst->xany.display = d;
    dst->xany.window = (Window)src->win;
    if (src->ev_type == Expose) {
        dst->xexpose.x = src->x;
        dst->xexpose.y = src->y;
        dst->xexpose.width = (int)src->w;
        dst->xexpose.height = (int)src->h;
    } else if (src->ev_type == KeyPress || src->ev_type == KeyRelease) {
        dst->xkey.keycode = src->code;
        dst->xkey.state = src->state;
    } else if (src->ev_type == ButtonPress || src->ev_type == ButtonRelease) {
        dst->xbutton.x = src->x;
        dst->xbutton.y = src->y;
        dst->xbutton.button = src->code;
        dst->xbutton.state = src->state;
    } else if (src->ev_type == MotionNotify) {
        dst->xmotion.x = src->x;
        dst->xmotion.y = src->y;
        dst->xmotion.state = src->state;
    }
}

int XPending(Display *display)
{
    struct pollfd pfd;
    if (display == NULL)
        return 0;
    while (display->ev_count < X_EV_QUEUE_CAP) {
        struct tu_x_reply_or_event pkt;
        pfd.fd = display->fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        if (poll(&pfd, 1, 0) <= 0)
            break;
        if (x_read_all(display->fd, &pkt, (uint32_t)sizeof(pkt), 100) < 0)
            break;
        if (pkt.pkt_type == TU_X_PKT_EVENT)
            push_ev(display, &pkt);
    }
    return display->ev_count;
}

int XNextEvent(Display *display, XEvent *event_return)
{
    if (display == NULL || event_return == NULL)
        return -1;
    while (display->ev_count == 0) {
        struct tu_x_reply_or_event pkt;
        if (x_read_all(display->fd, &pkt, (uint32_t)sizeof(pkt), 5000) < 0)
            return -1;
        if (pkt.pkt_type == TU_X_PKT_EVENT)
            push_ev(display, &pkt);
    }
    convert_ev(display, &display->evq[display->ev_head], event_return);
    display->ev_head = (display->ev_head + 1) % X_EV_QUEUE_CAP;
    display->ev_count--;
    return 0;
}

int XFlush(Display *display)
{
    return XSync(display, False);
}

int XSync(Display *display, Bool discard)
{
    struct tu_x_req req;
    if (display == NULL)
        return -1;
    if (discard) {
        display->ev_head = 0;
        display->ev_tail = 0;
        display->ev_count = 0;
    }
    memset(&req, 0, sizeof(req));
    req.op = TU_X_OP_SYNC;
    return wait_reply(display, send_req(display, &req), NULL);
}

KeySym XLookupKeysym(XKeyEvent *key_event, int index)
{
    (void)index;
    return key_event ? (KeySym)key_event->keycode : 0;
}

int XLookupString(XKeyEvent *event_struct, char *buffer_return,
                  int bytes_buffer, KeySym *keysym_return, void *status_in_out)
{
    (void)status_in_out;
    if (event_struct == NULL)
        return 0;
    if (keysym_return)
        *keysym_return = (KeySym)event_struct->keycode;
    if (buffer_return && bytes_buffer > 0 && event_struct->keycode < 128U) {
        buffer_return[0] = (char)event_struct->keycode;
        return 1;
    }
    return 0;
}

/* ---- property / pixmap / server helpers ---- */

static Atom x_atom_hash(const char *name)
{
    Atom h = 5381U;
    const unsigned char *p = (const unsigned char *)name;
    while (p != NULL && *p != '\0')
        h = (Atom)((h << 5) + h + *p++);
    return h;
}

int XChangeProperty(Display *display, Window w, Atom property, Atom type,
                    int format, int mode, const unsigned char *data, int nelements)
{
    (void)display;
    (void)w;
    (void)property;
    (void)type;
    (void)format;
    (void)mode;
    (void)data;
    (void)nelements;
    return Success;
}

int XGetWindowProperty(Display *display, Window w, Atom property,
                       long long_offset, long long_length, Bool del, Atom req_type,
                       Atom *actual_type_return, int *actual_format_return,
                       unsigned long *nitems_return, unsigned long *bytes_after_return,
                       unsigned char **prop_return)
{
    (void)display;
    (void)w;
    (void)property;
    (void)long_offset;
    (void)long_length;
    (void)del;
    (void)req_type;
    if (actual_type_return != NULL)
        *actual_type_return = None;
    if (actual_format_return != NULL)
        *actual_format_return = 0;
    if (nitems_return != NULL)
        *nitems_return = 0;
    if (bytes_after_return != NULL)
        *bytes_after_return = 0;
    if (prop_return != NULL)
        *prop_return = NULL;
    return Success;
}

int XFree(void *data)
{
    free(data);
    return 1;
}

int XInternAtoms(Display *display, char **names, int count, Bool only_if_exists,
                 Atom *atoms_return)
{
    int i;
    (void)display;
    (void)only_if_exists;
    for (i = 0; i < count; i++)
        atoms_return[i] = x_atom_hash(names[i]);
    return 1;
}

Pixmap XCreatePixmap(Display *display, Drawable d, unsigned int width,
                    unsigned int height, unsigned int depth)
{
    static XID next_pixmap = 100;
    (void)display;
    (void)d;
    (void)width;
    (void)height;
    (void)depth;
    return next_pixmap++;
}

int XSetCloseDownMode(Display *display, int close_mode)
{
    (void)display;
    (void)close_mode;
    return Success;
}

int XKillClient(Display *display, XID resource)
{
    (void)display;
    (void)resource;
    return 1;
}

int XGrabServer(Display *display)
{
    (void)display;
    return 1;
}

int XUngrabServer(Display *display)
{
    (void)display;
    return 1;
}

int XSetWindowBackgroundPixmap(Display *display, Window w, Pixmap pixmap)
{
    (void)display;
    (void)w;
    (void)pixmap;
    return 1;
}

int XGetGeometry(Display *display, Drawable d, Window *root_return, int *x_return,
                 int *y_return, unsigned int *width_return, unsigned int *height_return,
                 unsigned int *border_width_return, unsigned int *depth_return)
{
    (void)d;
    if (root_return != NULL)
        *root_return = 1;
    if (x_return != NULL)
        *x_return = 0;
    if (y_return != NULL)
        *y_return = 0;
    if (width_return != NULL)
        *width_return = (unsigned int)(display != NULL ? display->width : 0);
    if (height_return != NULL)
        *height_return = (unsigned int)(display != NULL ? display->height : 0);
    if (border_width_return != NULL)
        *border_width_return = 0;
    if (depth_return != NULL)
        *depth_return = 24;
    return 1;
}

Atom XInternAtom(Display *display, const char *atom_name, Bool only_if_exists)
{
    (void)display;
    (void)only_if_exists;
    return x_atom_hash(atom_name);
}
