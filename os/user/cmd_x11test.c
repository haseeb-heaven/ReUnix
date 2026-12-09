/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Standard <X11/Xlib.h> client test compiled via i386-trueunix-cc and
 * verified against /usr/bin/Xorg (/dev/fb0) in QEMU.
 */

#include <X11/Xlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    Display *dpy;
    int scr;
    Window win;
    GC gc;
    XEvent ev;
    int got_expose = 0;
    const char *msg = "TRUE UNIX X11";

    dpy = XOpenDisplay(":0");
    if (dpy == NULL) {
        printf("FAIL x11test XOpenDisplay\n");
        return 1;
    }
    scr = XDefaultScreen(dpy);
    if (XDisplayWidth(dpy, scr) < 640 || XDisplayHeight(dpy, scr) < 480) {
        printf("FAIL x11test screen geometry %dx%d\n",
               XDisplayWidth(dpy, scr), XDisplayHeight(dpy, scr));
        XCloseDisplay(dpy);
        return 1;
    }

    win = XCreateSimpleWindow(dpy, XRootWindow(dpy, scr),
                              80, 60, 420, 260, 2,
                              XWhitePixel(dpy, scr), 0x00243b55U);
    if (win == None) {
        printf("FAIL x11test XCreateSimpleWindow\n");
        XCloseDisplay(dpy);
        return 1;
    }
    XStoreName(dpy, win, "True Unix X11 Test");
    XSelectInput(dpy, win, ExposureMask);
    XMapWindow(dpy, win);

    gc = XCreateGC(dpy, win, 0, NULL);
    while (!got_expose) {
        if (XNextEvent(dpy, &ev) != 0)
            break;
        if (ev.type == Expose) {
            got_expose = 1;
            XSetForeground(dpy, gc, 0x003a7ca5U);
            XFillRectangle(dpy, win, gc, 20, 20, 380, 120);
            XSetForeground(dpy, gc, XWhitePixel(dpy, scr));
            XDrawRectangle(dpy, win, gc, 20, 20, 380, 120);
            XDrawString(dpy, win, gc, 40, 80, msg, (int)strlen(msg));
            XSync(dpy, False);
        }
    }

    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);

    if (!got_expose) {
        printf("FAIL x11test missing Expose\n");
        return 1;
    }
    printf("REUNIX_X11_CLIENT_OK\n");
    return 0;
}
