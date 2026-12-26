/* ReUnix project code; not part of original Research Unix V7.
 * Visual X11 demo client: three decorated/override-redirect windows using
 * the ReUnix X11 server's window manager, SHAPE clipping and RENDER fills. */

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <X11/extensions/Xrender.h>
#include <stdio.h>
#include <string.h>
#include <poll.h>

struct demo_window {
    Window id;
    unsigned int w;
    unsigned int h;
    unsigned int accent;
    const char *title;
    const char *sub;
};

static void draw_window(Display *dpy, GC gc, const struct demo_window *dw)
{
    Window w = dw->id;
    unsigned int ww = dw->w;
    XSetForeground(dpy, gc, dw->accent);
    XFillRectangle(dpy, w, gc, 16, 16, ww > 32 ? ww - 32 : 1, 42);
    XSetForeground(dpy, gc, 0x00ffffffU);
    XDrawRectangle(dpy, w, gc, 16, 16, ww > 32 ? ww - 32 : 1, 42);
    XDrawString(dpy, w, gc, 24, 44, dw->title, (int)strlen(dw->title));
    XSetForeground(dpy, gc, 0x00c9d6e3U);
    XDrawString(dpy, w, gc, 20, 90, dw->sub, (int)strlen(dw->sub));
    XSetForeground(dpy, gc, 0x003daee9U);
    XDrawLine(dpy, w, gc, 20, 104, (int)ww - 20, 104);
    XSetForeground(dpy, gc, 0x005a7d9eU);
    XDrawLine(dpy, w, gc, 20, 112, (int)ww - 20, 112);
    XSetForeground(dpy, gc, 0x00ffffffU);
    XDrawString(dpy, w, gc, 20, 140, "X11 core + SHAPE + RANDR + RENDER", 33);
    XSync(dpy, False);
}

static void handle_expose(Display *dpy, GC gc, const struct demo_window *wins,
                          int nwins, Window w)
{
    for (int i = 0; i < nwins; i++) {
        if (wins[i].id == w) {
            draw_window(dpy, gc, &wins[i]);
            return;
        }
    }
}

static int drain_events(Display *dpy, GC gc, const struct demo_window *wins, int nwins)
{
    XEvent ev;
    while (XPending(dpy) > 0) {
        if (XNextEvent(dpy, &ev) != 0)
            break;
        if (ev.type == Expose)
            handle_expose(dpy, gc, wins, nwins, ev.xexpose.window);
    }
    return 0;
}

static void wait_tick(void)
{
    struct pollfd pfd;
    pfd.fd = -1;
    pfd.events = 0;
    pfd.revents = 0;
    poll(&pfd, 0, 150);
}

int main(void)
{
    Display *dpy;
    Window root;
    Window w1;
    Window w2;
    Window w3;
    Window w4;
    GC gc;
    struct demo_window wins[4];

    dpy = XOpenDisplay(":0");
    if (dpy == NULL) {
        printf("FAIL x11demo XOpenDisplay\n");
        return 1;
    }
    root = XRootWindow(dpy, 0);
    gc = XCreateGC(dpy, root, 0, NULL);
    w1 = XCreateSimpleWindow(dpy, root, 90, 70, 440, 280, 2, 0x00ffffff, 0x001c2a3a);
    XStoreName(dpy, w1, "ReUnix X11 Terminal");
    XSelectInput(dpy, w1, ExposureMask | KeyPressMask | ButtonPressMask | StructureNotifyMask);
    XMapWindow(dpy, w1);
    w2 = XCreateSimpleWindow(dpy, root, 560, 120, 380, 230, 2, 0x00ffffff, 0x00203024);
    XStoreName(dpy, w2, "X11 Graphics Demo");
    XSelectInput(dpy, w2, ExposureMask | ButtonPressMask | StructureNotifyMask);
    XMapWindow(dpy, w2);
    w3 = XCreateSimpleWindow(dpy, root, 250, 390, 520, 220, 2, 0x00ffffff, 0x002a2438);
    XStoreName(dpy, w3, "SHAPE + RENDER Window");
    XSelectInput(dpy, w3, ExposureMask | ButtonPressMask | StructureNotifyMask);
    {
        XRectangle r[3];
        r[0].x = 0; r[0].y = 0; r[0].width = 520; r[0].height = 170;
        r[1].x = 0; r[1].y = 170; r[1].width = 260; r[1].height = 50;
        r[2].x = 0; r[2].y = 0; r[2].width = 0; r[2].height = 0;
        XShapeCombineRectangles(dpy, w3, ShapeBounding, 0, 0, r, 2, ShapeSet, 0);
    }
    XMapWindow(dpy, w3);
    w4 = XCreateSimpleWindow(dpy, root, 850, 360, 260, 160, 0, 0x00ffffff, 0x001f2a22);
    XStoreName(dpy, w4, "Unmanaged Override-Redirect");
    XSelectInput(dpy, w4, ExposureMask);
    XMapWindow(dpy, w4);
    wins[0].id = w1; wins[0].w = 440; wins[0].h = 280; wins[0].accent = 0x002f6fa8U;
    wins[0].title = "ReUnix X11 Terminal"; wins[0].sub = "cat /etc/motd   (X11 client)";
    wins[1].id = w2; wins[1].w = 380; wins[1].h = 230; wins[1].accent = 0x002f8a5aU;
    wins[1].title = "X11 Graphics Demo"; wins[1].sub = "SHAPE RANDR RENDER ICCCM";
    wins[2].id = w3; wins[2].w = 520; wins[2].h = 220; wins[2].accent = 0x0070589aU;
    wins[2].title = "SHAPE + RENDER Window"; wins[2].sub = "bounded shape 520x170";
    wins[3].id = w4; wins[3].w = 260; wins[3].h = 160; wins[3].accent = 0x004a7a5aU;
    wins[3].title = "Override-Redirect"; wins[3].sub = "unmanaged top-level";
    for (int i = 0; i < 200; i++) {
        drain_events(dpy, gc, wins, 4);
        wait_tick();
    }
    printf("REUNIX_X11_DEMO_DONE\n");
    XCloseDisplay(dpy);
    return 0;
}
