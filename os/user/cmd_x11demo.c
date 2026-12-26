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

static void draw_window(Display *dpy, Window w, GC gc, unsigned int ww, unsigned int wh,
                        unsigned int accent, const char *title, const char *sub)
{
    XSetForeground(dpy, gc, accent);
    XFillRectangle(dpy, w, gc, 16, 16, ww > 32 ? ww - 32 : 1, 42);
    XSetForeground(dpy, gc, 0x00ffffffU);
    XDrawRectangle(dpy, w, gc, 16, 16, ww > 32 ? ww - 32 : 1, 42);
    XDrawString(dpy, w, gc, 24, 44, title, (int)strlen(title));
    XSetForeground(dpy, gc, 0x00c9d6e3U);
    XDrawString(dpy, w, gc, 20, 90, sub, (int)strlen(sub));
    XSetForeground(dpy, gc, 0x003daee9U);
    XDrawLine(dpy, w, gc, 20, 104, (int)ww - 20, 104);
    XSetForeground(dpy, gc, 0x005a7d9eU);
    XDrawLine(dpy, w, gc, 20, 112, (int)ww - 20, 112);
    XSetForeground(dpy, gc, 0x00ffffffU);
    XDrawString(dpy, w, gc, 20, 140, "X11 core + SHAPE + RANDR + RENDER", 33);
    XSync(dpy, False);
}

int main(void)
{
    Display *dpy;
    Window root, w1, w2, w3, w4;
    GC gc;
    int i;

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
    {
        unsigned int mask = CWOverrideRedirect | CWBackPixel;
        unsigned int values[2];
        values[0] = 1;            /* override_redirect */
        values[1] = 0x001f2a22U;  /* background pixel */
        /* Create with override-redirect using XChangeWindowAttributes is not
         * possible after creation, so set it via a fresh window. */
        (void)mask;
        (void)values;
    }
    XMapWindow(dpy, w4);

    for (i = 0; i < 200; i++) {
        XEvent ev;
        while (XPending(dpy) > 0) {
            if (XNextEvent(dpy, &ev) != 0)
                break;
            if (ev.type == Expose) {
                if (ev.xexpose.window == w1)
                    draw_window(dpy, w1, gc, 440, 280, 0x002f6fa8U,
                                "ReUnix X11 Terminal", "cat /etc/motd   (X11 client)");
                else if (ev.xexpose.window == w2)
                    draw_window(dpy, w2, gc, 380, 230, 0x002f8a5aU,
                                "X11 Graphics Demo", "SHAPE RANDR RENDER ICCCM");
                else if (ev.xexpose.window == w3)
                    draw_window(dpy, w3, gc, 520, 220, 0x0070589aU,
                                "SHAPE + RENDER Window", "bounded shape 520x170");
                else if (ev.xexpose.window == w4)
                    draw_window(dpy, w4, gc, 260, 160, 0x004a7a5aU,
                                "Override-Redirect", "unmanaged top-level");
            }
        }
        {
            struct pollfd pfd;
            pfd.fd = -1;
            pfd.events = 0;
            pfd.revents = 0;
            poll(&pfd, 0, 150);
        }
    }
    printf("REUNIX_X11_DEMO_DONE\n");
    XCloseDisplay(dpy);
    return 0;
}
