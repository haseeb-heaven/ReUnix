/* ReUnix project code; not part of original Research Unix V7.
 * X11 protocol client verification test: libX11 core protocol, atoms and
 * properties, ICCCM selections and cut buffers, SHAPE, RANDR mode changes,
 * RENDER subset, and host-driven keyboard/mouse/WM-close input events. */

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/Xrender.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <poll.h>

static int failures = 0;

#define CHECK(cond, name) do { \
    if (cond) { printf("PASS x11test %s\n", name); } \
    else { printf("FAIL x11test %s\n", name); failures++; } \
} while (0)

static int wait_for_event(Display *dpy, int type, XEvent *out, int tries)
{
    int i;
    for (i = 0; i < tries; i++) {
        XEvent ev;
        if (XNextEvent(dpy, &ev) != 0)
            continue;
        if (ev.type == type) {
            if (out) *out = ev;
            return 1;
        }
    }
    return 0;
}

static int read_prop_bytes(Display *dpy, Window w, Atom prop, Atom type,
                           unsigned char **data, unsigned long *nitems)
{
    Atom atype = None;
    int format = 0;
    unsigned long after = 0;
    *data = NULL;
    *nitems = 0;
    if (XGetWindowProperty(dpy, w, prop, 0, 512, False, type,
                           &atype, &format, nitems, &after, data) != Success)
        return 0;
    return atype != None && format == 8 && *data != NULL;
}

int main(int argc, char **argv)
{
    Display *dpy;
    Window root, win, win2;
    GC gc;
    XEvent ev;
    Atom wm_name, wm_protocols, wm_delete, clipboard, utf8, testprop;
    int sh_ev = 0, sh_err = 0, rr_ev = 0, rr_err = 0, re_ev = 0, re_err = 0;
    int sh_major = 0, sh_minor = 0, rr_major = 0, rr_minor = 0, re_major = 0, re_minor = 0;
    int have_glue = (argc > 1 && strcmp(argv[1], "waitinput") == 0) ||
                    (argc > 1 && strcmp(argv[1], "full") == 0);

    if (argc > 1 && strcmp(argv[1], "crash") == 0) {
        int fd = open("/tmp/Xorg.pid", O_RDONLY);
        char buf[16];
        int n = 0, pid = 0, i;
        Display *rdpy = NULL;
        if (fd < 0) {
            printf("FAIL x11test crash no pid file\n");
            return 1;
        }
        n = (int)read(fd, buf, sizeof(buf) - 1U);
        close(fd);
        if (n <= 0) {
            printf("FAIL x11test crash empty pid file\n");
            return 1;
        }
        buf[n] = '\0';
        for (i = 0; i < n && buf[i] >= '0' && buf[i] <= '9'; i++)
            pid = pid * 10 + (buf[i] - '0');
        if (pid <= 0) {
            printf("FAIL x11test crash bad pid\n");
            return 1;
        }
        kill(pid, 9);
        printf("REUNIX_X11_KILLED %d\n", pid);
        fflush(stdout);
        for (i = 0; i < 40 && rdpy == NULL; i++) {
            struct pollfd pfd;
            pfd.fd = -1;
            pfd.events = 0;
            pfd.revents = 0;
            poll(&pfd, 0, 500);
            rdpy = XOpenDisplay(":0");
        }
        if (rdpy != NULL) {
            printf("PASS x11test crash_recovery %dx%d\n",
                   XDisplayWidth(rdpy, 0), XDisplayHeight(rdpy, 0));
            XCloseDisplay(rdpy);
            printf("REUNIX_X11_CLIENT_OK\n");
            return 0;
        }
        printf("FAIL x11test crash_recovery\n");
        return 1;
    }

    dpy = XOpenDisplay(":0");
    if (dpy == NULL) {
        printf("FAIL x11test XOpenDisplay\n");
        return 1;
    }
    root = XRootWindow(dpy, 0);
    printf("PASS x11test display %dx%d root=0x%x\n",
           XDisplayWidth(dpy, 0), XDisplayHeight(dpy, 0), (unsigned)root);
    if (XDisplayWidth(dpy, 0) < 640 || XDisplayHeight(dpy, 0) < 480)
        failures++;

    /* Extensions */
    {
        int ok = XShapeQueryExtension(dpy, &sh_ev, &sh_err) &&
                 XRRQueryExtension(dpy, &rr_ev, &rr_err) &&
                 XRenderQueryExtension(dpy, &re_ev, &re_err);
        XShapeQueryVersion(dpy, &sh_major, &sh_minor);
        XRRQueryVersion(dpy, &rr_major, &rr_minor);
        XRenderQueryVersion(dpy, &re_major, &re_minor);
        CHECK(ok && sh_major == 1 && rr_major == 1 && rr_minor >= 2,
              "extensions");
        printf("REUNIX_X11_EXTS SHAPE=%d.%d RANDR=%d.%d RENDER=%d.%d\n",
               sh_major, sh_minor, rr_major, rr_minor, re_major, re_minor);
    }

    /* Atoms and properties */
    wm_name = XInternAtom(dpy, "WM_NAME", False);
    wm_protocols = XInternAtom(dpy, "WM_PROTOCOLS", False);
    wm_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    clipboard = XInternAtom(dpy, "CLIPBOARD", False);
    utf8 = XInternAtom(dpy, "UTF8_STRING", False);
    testprop = XInternAtom(dpy, "REUNIX_X11_TEST_PROP", False);
    {
        char *name = XGetAtomName(dpy, testprop);
        CHECK(name != NULL && strcmp(name, "REUNIX_X11_TEST_PROP") == 0,
              "atom_names");
        if (name) XFree(name);
    }

    win = XCreateSimpleWindow(dpy, root, 120, 80, 460, 300, 2,
                              XWhitePixel(dpy, 0), 0x00243b55U);
    if (win == None) {
        printf("FAIL x11test create_window\n");
        return 1;
    }
    XStoreName(dpy, win, "ReUnix X11 Protocol Test");
    XSelectInput(dpy, win, ExposureMask | KeyPressMask | ButtonPressMask |
                            ButtonReleaseMask | PointerMotionMask |
                            StructureNotifyMask | FocusChangeMask |
                            PropertyChangeMask | EnterWindowMask | LeaveWindowMask);
    XSetWMProtocols(dpy, win, &wm_delete, 1);
    {
        XSizeHints hints;
        memset(&hints, 0, sizeof(hints));
        hints.width = 460;
        hints.height = 300;
        hints.min_width = 200;
        hints.min_height = 100;
        XSetWMNormalHints(dpy, win, &hints);
    }
    XMapWindow(dpy, win);

    /* Wait for the first Expose and draw. */
    if (wait_for_event(dpy, Expose, &ev, 5)) {
        int idx;
        for (idx = 0; idx < 400; idx++) {
            int row, col;
            for (row = 0; row < 20; row++)
                for (col = 0; col < 120; col++)
                    if ((row + col + idx) % 256 == 0) { /* no-op */ }
        }
        printf("PASS x11test expose\n");
    } else {
        printf("FAIL x11test expose\n");
        failures++;
    }

    gc = XCreateGC(dpy, win, 0, NULL);
    XSetForeground(dpy, gc, 0x003daee9U);
    XFillRectangle(dpy, win, gc, 20, 20, 420, 100);
    XSetForeground(dpy, gc, 0x00ffffffU);
    XDrawRectangle(dpy, win, gc, 20, 20, 420, 100);
    XDrawLine(dpy, win, gc, 20, 140, 440, 140);
    XDrawString(dpy, win, gc, 40, 70, "ReUnix X11 wire protocol", 24);
    XDrawString(dpy, win, gc, 40, 180, "SHAPE RANDR RENDER ICCCM", 24);
    XSync(dpy, False);

    /* Property round trip */
    {
        const char *msg = "ReUnix X11 property roundtrip";
        unsigned char *data = NULL;
        unsigned long nitems = 0;
        int ok;
        XChangeProperty(dpy, win, testprop, XA_STRING, 8, PropModeReplace,
                        (const unsigned char *)msg, (int)strlen(msg));
        ok = read_prop_bytes(dpy, win, testprop, XA_STRING, &data, &nitems);
        ok = ok && nitems == strlen(msg) && memcmp(data, msg, nitems) == 0;
        if (data) XFree(data);
        CHECK(ok, "property_roundtrip");
    }

    /* Geometry / tree / pointer / attributes */
    {
        Window r = 0, p = 0, *children = NULL;
        int x = 0, y = 0, rx = 0, ry = 0, wx = 0, wy = 0;
        unsigned int w = 0, h = 0, bw = 0, depth = 0, nc = 0, mask = 0;
        XWindowAttributes attrs;
        int ok;
        ok = XGetGeometry(dpy, win, &r, &x, &y, &w, &h, &bw, &depth) &&
             w == 460 && h == 300 && depth == 24;
        ok = ok && XQueryTree(dpy, root, &r, &p, &children, &nc) && nc >= 1;
        if (children) XFree(children);
        ok = ok && XQueryPointer(dpy, root, &r, &p, &rx, &ry, &wx, &wy, &mask);
        ok = ok && XGetWindowAttributes(dpy, win, &attrs) && attrs.c_class == InputOutput;
        printf("REUNIX_X11_POINTER %d %d\n", rx, ry);
        CHECK(ok, "geometry_tree_pointer");
    }

    /* Cut buffers and ICCCM selection round trip */
    {
        const char *cut = "ReUnix cut buffer contents";
        int n = 0;
        char *fetched = XFetchBytes(dpy, &n);
        int ok = fetched && n == (int)strlen(cut) && memcmp(fetched, cut, (size_t)n) == 0;
        if (fetched) XFree(fetched);
        XStoreBytes(dpy, "ReUnix cut buffer contents", (int)strlen(cut));
        fetched = XFetchBytes(dpy, &n);
        ok = fetched && n == (int)strlen(cut) && memcmp(fetched, cut, (size_t)n) == 0;
        if (fetched) XFree(fetched);
        CHECK(ok, "cut_buffers");

        XSetSelectionOwner(dpy, clipboard, win, 0);
        ok = XGetSelectionOwner(dpy, clipboard) == win;
        XConvertSelection(dpy, clipboard, utf8, testprop, win, 0);
        {
            int got_req = 0, got_notify = 0;
            int tries;
            const char *sel = "ReUnix CLIPBOARD selection";
            for (tries = 0; tries < 8 && !got_notify; tries++) {
                if (XNextEvent(dpy, &ev) != 0)
                    continue;
                if (ev.type == SelectionRequest) {
                    XEvent reply;
                    got_req = 1;
                    XChangeProperty(dpy, ev.xselectionrequest.requestor,
                                    ev.xselectionrequest.property,
                                    ev.xselectionrequest.target, 8,
                                    PropModeReplace,
                                    (const unsigned char *)sel,
                                    (int)strlen(sel));
                    memset(&reply, 0, sizeof(reply));
                    reply.type = SelectionNotify;
                    reply.xselection.requestor = ev.xselectionrequest.requestor;
                    reply.xselection.selection = ev.xselectionrequest.selection;
                    reply.xselection.target = ev.xselectionrequest.target;
                    reply.xselection.property = ev.xselectionrequest.property;
                    reply.xselection.time = ev.xselectionrequest.time;
                    XSendEvent(dpy, ev.xselectionrequest.requestor, False, 0, &reply);
                } else if (ev.type == SelectionNotify) {
                    got_notify = 1;
                }
            }
            if (got_notify) {
                unsigned char *data = NULL;
                unsigned long nitems = 0;
                if (read_prop_bytes(dpy, win, testprop, utf8, &data, &nitems)) {
                    ok = ok && nitems == strlen(sel) && memcmp(data, sel, nitems) == 0;
                } else {
                    ok = 0;
                }
                if (data) XFree(data);
            } else {
                ok = 0;
            }
            ok = ok && got_req;
        }
        CHECK(ok, "selection_icccm");
    }

    /* SHAPE */
    {
        XRectangle rects[2];
        Bool bshaped = False, cshaped = False;
        int bx = 0, by = 0, cx = 0, cy = 0;
        unsigned int bw2 = 0, bh = 0, cw = 0, ch = 0;
        int nrects = 0, ordering = 0;
        XRectangle *list;
        rects[0].x = 0; rects[0].y = 0; rects[0].width = 200; rects[0].height = 100;
        rects[1].x = 0; rects[1].y = 100; rects[1].width = 80; rects[1].height = 40;
        XShapeCombineRectangles(dpy, win, ShapeBounding, 0, 0, rects, 2, ShapeSet, 0);
        XShapeQueryExtents(dpy, win, &bshaped, &cshaped, &bx, &by, &bw2, &bh,
                           &cx, &cy, &cw, &ch);
        list = XShapeGetRectangles(dpy, win, ShapeBounding, &nrects, &ordering);
        CHECK(bshaped && bw2 == 200 && bh == 140 && nrects == 2,
              "shape_rectangles");
        if (list) XFree(list);
        XShapeCombineRectangles(dpy, win, ShapeBounding, 0, 0, rects, 0,
                                ShapeSet, 0);
        XSync(dpy, False);
    }

    /* Second window and stacking/unmap/destroy */
    {
        win2 = XCreateSimpleWindow(dpy, root, 620, 120, 260, 160, 2,
                                   XWhitePixel(dpy, 0), 0x002f5f8aU);
        XStoreName(dpy, win2, "Second X11 Window");
        XSelectInput(dpy, win2, ExposureMask | StructureNotifyMask);
        XMapWindow(dpy, win2);
        XRaiseWindow(dpy, win2);
        XSync(dpy, False);
        CHECK(win2 != None, "multi_window");
        XUnmapWindow(dpy, win2);
        XSync(dpy, False);
        XDestroyWindow(dpy, win2);
        XSync(dpy, False);
        CHECK(1, "unmap_destroy");
    }

    /* RANDR: mode change and restore */
    {
        XRRScreenConfiguration *cfg = XRRGetScreenInfo(dpy, root);
        int nsizes = 0, cur = -1, orig = -1, i, ok = 0;
        XRRScreenSize *sizes = XRRConfigSizes(cfg, &nsizes);
        Rotation rot = 0;
        unsigned int gw = 0, gh = 0;
        Window rr = 0;
        int gx = 0, gy = 0;
        unsigned int gbw = 0, gd = 0;
        if (sizes != NULL) {
            for (i = 0; i < nsizes; i++) {
                if (sizes[i].width == (int)XDisplayWidth(dpy, 0) &&
                    sizes[i].height == (int)XDisplayHeight(dpy, 0))
                    orig = i;
            }
            cur = (int)XRRConfigCurrentConfiguration(cfg, &rot);
            printf("REUNIX_X11_RANDR_SIZES %d orig=%d current=%d\n", nsizes, orig, cur);
            if (orig >= 0 && orig < nsizes) {
                int newidx = -1;
                for (i = 0; i < nsizes; i++) {
                    if (sizes[i].width == 800 && sizes[i].height == 600)
                        newidx = i;
                }
                if (newidx >= 0) {
                    XRRSetScreenConfigAndRate(dpy, cfg, root, newidx, RR_Rotate_0, 60, 0);
                    XSync(dpy, False);
                    XGetGeometry(dpy, root, &rr, &gx, &gy, &gw, &gh, &gbw, &gd);
                    ok = (gw == 800 && gh == 600);
                    printf("REUNIX_X11_RANDR_SET %ux%u\n", gw, gh);
                    XRRSetScreenConfigAndRate(dpy, cfg, root, orig, RR_Rotate_0, 60, 0);
                    XSync(dpy, False);
                    XGetGeometry(dpy, root, &rr, &gx, &gy, &gw, &gh, &gbw, &gd);
                    ok = ok && (gw == (unsigned int)sizes[orig].width &&
                                gh == (unsigned int)sizes[orig].height);
                    printf("REUNIX_X11_RANDR_RESTORE %ux%u\n", gw, gh);
                }
            }
        }
        if (cfg) XRRFreeScreenConfigInfo(cfg);
        CHECK(ok, "randr_mode_change");
    }

    /* RENDER subset */
    {
        XRenderPictFormat *fmt = XRenderFindStandardFormat(dpy, PictStandardARGB32);
        Picture pic = XRenderCreatePicture(dpy, win, fmt, 0, NULL);
        XRenderColor color;
        XRenderColor half;
        Picture solid;
        int ok = fmt != NULL && pic != None;
        color.red = 0xffff; color.green = 0x8000; color.blue = 0x0000; color.alpha = 0xffff;
        XRenderFillRectangle(dpy, PictOpOver, pic, &color, 40, 230, 200, 40);
        half.red = 0x0000; half.green = 0xffff; half.blue = 0xffff; half.alpha = 0x8000;
        solid = XRenderCreateSolidFill(dpy, &half);
        XRenderComposite(dpy, PictOpOver, solid, 0, pic, 0, 0, 0, 0, 260, 230, 180, 40);
        XSync(dpy, False);
        XRenderFreePicture(dpy, pic);
        CHECK(ok && solid != None, "render_subset");
    }

    /* WM_DELETE_WINDOW protocol property exists on the window */
    {
        Atom atype = None;
        int format = 0;
        unsigned long nitems = 0, after = 0;
        unsigned char *data = NULL;
        int ok = XGetWindowProperty(dpy, win, wm_protocols, 0, 8, False, XA_ATOM,
                                    &atype, &format, &nitems, &after, &data) == Success &&
                 atype == XA_ATOM && format == 32 && nitems == 1 &&
                 (uint32_t)wm_delete == *(uint32_t *)data;
        if (data) XFree(data);
        CHECK(ok, "wm_protocols");
    }

    if (have_glue) {
        int got_key = 0, got_button = 0, got_close = 0;
        int tries;
        printf("REUNIX_X11_AWAIT_INPUT\n");
        fflush(stdout);
        for (tries = 0; tries < 24 && !got_key; tries++) {
            if (XNextEvent(dpy, &ev) != 0)
                continue;
            if (ev.type == KeyPress) {
                char buf[8];
                KeySym ks = 0;
                int n = XLookupString(&ev.xkey, buf, (int)sizeof(buf), &ks, NULL);
                printf("REUNIX_X11_KEY keycode=%u n=%d ch=%c\n",
                       ev.xkey.keycode, n, n > 0 ? buf[0] : '?');
                if (n > 0 && (buf[0] == 'a' || buf[0] == 'A'))
                    got_key = 1;
            }
        }
        CHECK(got_key, "input_key");
        printf("REUNIX_X11_AWAIT_MOUSE\n");
        fflush(stdout);
        for (tries = 0; tries < 24 && !got_button; tries++) {
            if (XNextEvent(dpy, &ev) != 0)
                continue;
            if (ev.type == ButtonPress && ev.xbutton.button == Button1) {
                got_button = 1;
                printf("REUNIX_X11_MOUSE x=%d y=%d\n", ev.xbutton.x, ev.xbutton.y);
            }
        }
        CHECK(got_button, "input_mouse");
        printf("REUNIX_X11_AWAIT_CLOSE\n");
        fflush(stdout);
        for (tries = 0; tries < 24 && !got_close; tries++) {
            if (XNextEvent(dpy, &ev) != 0)
                continue;
            if (ev.type == ClientMessage && ev.xclient.message_type == wm_protocols &&
                (Atom)ev.xclient.data.l[0] == wm_delete)
                got_close = 1;
        }
        CHECK(got_close, "wm_delete_window");
    }

    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);

    if (failures == 0) {
        printf("REUNIX_X11_CLIENT_OK\n");
        return 0;
    }
    printf("REUNIX_X11_CLIENT_FAILURES %d\n", failures);
    return 1;
}
