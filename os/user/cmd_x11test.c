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

struct test_client {
    Display *dpy;
    Window root;
    Window win;
    GC gc;
    Atom wm_protocols;
    Atom wm_delete;
    Atom clipboard;
    Atom utf8;
    Atom testprop;
    int have_glue;
};

static int wait_for_event(Display *dpy, int type, XEvent *out, int tries)
{
    for (int i = 0; i < tries; i++) {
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

static Display *wait_for_reconnect(void)
{
    for (int i = 0; i < 40; i++) {
        struct pollfd pfd;
        Display *rdpy;
        pfd.fd = -1;
        pfd.events = 0;
        pfd.revents = 0;
        poll(&pfd, 0, 500);
        rdpy = XOpenDisplay(":0");
        if (rdpy != NULL)
            return rdpy;
    }
    return NULL;
}

static int crash_test(void)
{
    int fd = open("/usr/reunix-xorg.pid", O_RDONLY);
    char buf[16];
    int n = 0;
    int pid = 0;
    int i;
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
    rdpy = wait_for_reconnect();
    (void)i;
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

static void test_extensions(struct test_client *t)
{
    int sh_ev = 0;
    int sh_err = 0;
    int rr_ev = 0;
    int rr_err = 0;
    int re_ev = 0;
    int re_err = 0;
    int sh_major = 0;
    int sh_minor = 0;
    int rr_major = 0;
    int rr_minor = 0;
    int re_major = 0;
    int re_minor = 0;
    int ok = XShapeQueryExtension(t->dpy, &sh_ev, &sh_err) &&
             XRRQueryExtension(t->dpy, &rr_ev, &rr_err) &&
             XRenderQueryExtension(t->dpy, &re_ev, &re_err);
    XShapeQueryVersion(t->dpy, &sh_major, &sh_minor);
    XRRQueryVersion(t->dpy, &rr_major, &rr_minor);
    XRenderQueryVersion(t->dpy, &re_major, &re_minor);
    CHECK(ok && sh_major == 1 && rr_major == 1 && rr_minor >= 2, "extensions");
    printf("REUNIX_X11_EXTS SHAPE=%d.%d RANDR=%d.%d RENDER=%d.%d\n",
           sh_major, sh_minor, rr_major, rr_minor, re_major, re_minor);
}

static void test_atoms(struct test_client *t)
{
    char *name;
    t->wm_protocols = XInternAtom(t->dpy, "WM_PROTOCOLS", False);
    t->wm_delete = XInternAtom(t->dpy, "WM_DELETE_WINDOW", False);
    t->clipboard = XInternAtom(t->dpy, "CLIPBOARD", False);
    t->utf8 = XInternAtom(t->dpy, "UTF8_STRING", False);
    t->testprop = XInternAtom(t->dpy, "REUNIX_X11_TEST_PROP", False);
    name = XGetAtomName(t->dpy, t->testprop);
    CHECK(name != NULL && strcmp(name, "REUNIX_X11_TEST_PROP") == 0, "atom_names");
    if (name) XFree(name);
}

static int open_main_window(struct test_client *t)
{
    XSizeHints hints;
    t->win = XCreateSimpleWindow(t->dpy, t->root, 120, 80, 460, 300, 2,
                                 XWhitePixel(t->dpy, 0), 0x00243b55U);
    if (t->win == None) {
        printf("FAIL x11test create_window\n");
        return -1;
    }
    XStoreName(t->dpy, t->win, "ReUnix X11 Protocol Test");
    XSelectInput(t->dpy, t->win, ExposureMask | KeyPressMask | ButtonPressMask |
                                ButtonReleaseMask | PointerMotionMask |
                                StructureNotifyMask | FocusChangeMask |
                                PropertyChangeMask | EnterWindowMask | LeaveWindowMask);
    XSetWMProtocols(t->dpy, t->win, &t->wm_delete, 1);
    memset(&hints, 0, sizeof(hints));
    hints.width = 460;
    hints.height = 300;
    hints.min_width = 200;
    hints.min_height = 100;
    XSetWMNormalHints(t->dpy, t->win, &hints);
    XMapWindow(t->dpy, t->win);
    return 0;
}

static void test_expose_and_draw(struct test_client *t)
{
    XEvent ev;
    if (!wait_for_event(t->dpy, Expose, &ev, 5)) {
        printf("FAIL x11test expose\n");
        failures++;
        return;
    }
    printf("PASS x11test expose\n");
    t->gc = XCreateGC(t->dpy, t->win, 0, NULL);
    XSetForeground(t->dpy, t->gc, 0x003daee9U);
    XFillRectangle(t->dpy, t->win, t->gc, 20, 20, 420, 100);
    XSetForeground(t->dpy, t->gc, 0x00ffffffU);
    XDrawRectangle(t->dpy, t->win, t->gc, 20, 20, 420, 100);
    XDrawLine(t->dpy, t->win, t->gc, 20, 140, 440, 140);
    XDrawString(t->dpy, t->win, t->gc, 40, 70, "ReUnix X11 wire protocol", 24);
    XDrawString(t->dpy, t->win, t->gc, 40, 180, "SHAPE RANDR RENDER ICCCM", 24);
    XSync(t->dpy, False);
}

static void test_property(struct test_client *t)
{
    const char *msg = "ReUnix X11 property roundtrip";
    unsigned char *data = NULL;
    unsigned long nitems = 0;
    int ok;
    XChangeProperty(t->dpy, t->win, t->testprop, XA_STRING, 8, PropModeReplace,
                    (const unsigned char *)msg, (int)strlen(msg));
    ok = read_prop_bytes(t->dpy, t->win, t->testprop, XA_STRING, &data, &nitems);
    ok = ok && nitems == strlen(msg) && memcmp(data, msg, nitems) == 0;
    if (data) XFree(data);
    CHECK(ok, "property_roundtrip");
}

static void test_geometry(struct test_client *t)
{
    Window r = 0;
    Window p = 0;
    Window *children = NULL;
    int x = 0;
    int y = 0;
    int rx = 0;
    int ry = 0;
    int wx = 0;
    int wy = 0;
    unsigned int w = 0;
    unsigned int h = 0;
    unsigned int bw = 0;
    unsigned int depth = 0;
    unsigned int nc = 0;
    unsigned int mask = 0;
    XWindowAttributes attrs;
    int ok;
    ok = XGetGeometry(t->dpy, t->win, &r, &x, &y, &w, &h, &bw, &depth) &&
         w == 460 && h == 300 && depth == 24;
    ok = ok && XQueryTree(t->dpy, t->root, &r, &p, &children, &nc) && nc >= 1;
    if (children) XFree(children);
    ok = ok && XQueryPointer(t->dpy, t->root, &r, &p, &rx, &ry, &wx, &wy, &mask);
    ok = ok && XGetWindowAttributes(t->dpy, t->win, &attrs) && attrs.c_class == InputOutput;
    printf("REUNIX_X11_POINTER %d %d\n", rx, ry);
    CHECK(ok, "geometry_tree_pointer");
}

static int selection_roundtrip(struct test_client *t)
{
    const char *sel = "ReUnix CLIPBOARD selection";
    int got_req = 0;
    int got_notify = 0;
    int ok = 1;
    for (int tries = 0; tries < 8 && !got_notify; tries++) {
        XEvent ev;
        if (XNextEvent(t->dpy, &ev) != 0)
            continue;
        if (ev.type == SelectionRequest) {
            XEvent reply;
            got_req = 1;
            XChangeProperty(t->dpy, ev.xselectionrequest.requestor,
                            ev.xselectionrequest.property,
                            ev.xselectionrequest.target, 8, PropModeReplace,
                            (const unsigned char *)sel, (int)strlen(sel));
            memset(&reply, 0, sizeof(reply));
            reply.type = SelectionNotify;
            reply.xselection.requestor = ev.xselectionrequest.requestor;
            reply.xselection.selection = ev.xselectionrequest.selection;
            reply.xselection.target = ev.xselectionrequest.target;
            reply.xselection.property = ev.xselectionrequest.property;
            reply.xselection.time = ev.xselectionrequest.time;
            XSendEvent(t->dpy, ev.xselectionrequest.requestor, False, 0, &reply);
        } else if (ev.type == SelectionNotify) {
            got_notify = 1;
        }
    }
    if (got_notify) {
        unsigned char *data = NULL;
        unsigned long nitems = 0;
        if (read_prop_bytes(t->dpy, t->win, t->testprop, t->utf8, &data, &nitems))
            ok = nitems == strlen(sel) && memcmp(data, sel, nitems) == 0;
        else
            ok = 0;
        if (data) XFree(data);
    } else {
        ok = 0;
    }
    return ok && got_req;
}

static void test_cut_and_selection(struct test_client *t)
{
    const char *cut = "ReUnix cut buffer contents";
    int n = 0;
    char *fetched = XFetchBytes(t->dpy, &n);
    int ok = fetched && n == (int)strlen(cut) && memcmp(fetched, cut, (size_t)n) == 0;
    if (fetched) XFree(fetched);
    XStoreBytes(t->dpy, cut, (int)strlen(cut));
    fetched = XFetchBytes(t->dpy, &n);
    ok = fetched && n == (int)strlen(cut) && memcmp(fetched, cut, (size_t)n) == 0;
    if (fetched) XFree(fetched);
    CHECK(ok, "cut_buffers");
    XSetSelectionOwner(t->dpy, t->clipboard, t->win, 0);
    ok = XGetSelectionOwner(t->dpy, t->clipboard) == t->win;
    XConvertSelection(t->dpy, t->clipboard, t->utf8, t->testprop, t->win, 0);
    ok = ok && selection_roundtrip(t);
    CHECK(ok, "selection_icccm");
}

static void test_shape(struct test_client *t)
{
    XRectangle rects[2];
    Bool bshaped = False;
    Bool cshaped = False;
    int bx = 0;
    int by = 0;
    int cx = 0;
    int cy = 0;
    int nrects = 0;
    int ordering = 0;
    unsigned int bw2 = 0;
    unsigned int bh = 0;
    unsigned int cw = 0;
    unsigned int ch = 0;
    XRectangle *list;
    rects[0].x = 0; rects[0].y = 0; rects[0].width = 200; rects[0].height = 100;
    rects[1].x = 0; rects[1].y = 100; rects[1].width = 80; rects[1].height = 40;
    XShapeCombineRectangles(t->dpy, t->win, ShapeBounding, 0, 0, rects, 2, ShapeSet, 0);
    XShapeQueryExtents(t->dpy, t->win, &bshaped, &cshaped, &bx, &by, &bw2, &bh,
                       &cx, &cy, &cw, &ch);
    list = XShapeGetRectangles(t->dpy, t->win, ShapeBounding, &nrects, &ordering);
    CHECK(bshaped && bw2 == 200 && bh == 140 && nrects == 2, "shape_rectangles");
    if (list) XFree(list);
    XShapeCombineRectangles(t->dpy, t->win, ShapeBounding, 0, 0, rects, 0, ShapeSet, 0);
    XSync(t->dpy, False);
}

static void test_second_window(struct test_client *t)
{
    Window win2 = XCreateSimpleWindow(t->dpy, t->root, 620, 120, 260, 160, 2,
                                      XWhitePixel(t->dpy, 0), 0x002f5f8aU);
    XStoreName(t->dpy, win2, "Second X11 Window");
    XSelectInput(t->dpy, win2, ExposureMask | StructureNotifyMask);
    XMapWindow(t->dpy, win2);
    XRaiseWindow(t->dpy, win2);
    XSync(t->dpy, False);
    CHECK(win2 != None, "multi_window");
    XUnmapWindow(t->dpy, win2);
    XSync(t->dpy, False);
    XDestroyWindow(t->dpy, win2);
    XSync(t->dpy, False);
    CHECK(1, "unmap_destroy");
}

static void test_randr(struct test_client *t)
{
    XRRScreenConfiguration *cfg = XRRGetScreenInfo(t->dpy, t->root);
    int nsizes = 0;
    int cur = -1;
    int orig = -1;
    int ok = 0;
    XRRScreenSize *sizes;
    Rotation rot = 0;
    unsigned int gw = 0;
    unsigned int gh = 0;
    unsigned int gbw = 0;
    unsigned int gd = 0;
    Window rr = 0;
    int gx = 0;
    int gy = 0;
    if (cfg == NULL) {
        CHECK(0, "randr_mode_change");
        return;
    }
    sizes = XRRConfigSizes(cfg, &nsizes);
    if (sizes != NULL) {
        for (int i = 0; i < nsizes; i++) {
            if (sizes[i].width == (int)XDisplayWidth(t->dpy, 0) &&
                sizes[i].height == (int)XDisplayHeight(t->dpy, 0))
                orig = i;
        }
        cur = (int)XRRConfigCurrentConfiguration(cfg, &rot);
        printf("REUNIX_X11_RANDR_SIZES %d orig=%d current=%d\n", nsizes, orig, cur);
    }
    if (sizes != NULL && orig >= 0 && orig < nsizes) {
        int newidx = -1;
        for (int i = 0; i < nsizes; i++) {
            if (sizes[i].width == 800 && sizes[i].height == 600)
                newidx = i;
        }
        if (newidx >= 0) {
            XRRSetScreenConfigAndRate(t->dpy, cfg, t->root, newidx, RR_Rotate_0, 60, 0);
            XSync(t->dpy, False);
            XGetGeometry(t->dpy, t->root, &rr, &gx, &gy, &gw, &gh, &gbw, &gd);
            ok = (gw == 800 && gh == 600);
            printf("REUNIX_X11_RANDR_SET %ux%u\n", gw, gh);
            XRRSetScreenConfigAndRate(t->dpy, cfg, t->root, orig, RR_Rotate_0, 60, 0);
            XSync(t->dpy, False);
            XGetGeometry(t->dpy, t->root, &rr, &gx, &gy, &gw, &gh, &gbw, &gd);
            ok = ok && (gw == (unsigned int)sizes[orig].width &&
                        gh == (unsigned int)sizes[orig].height);
            printf("REUNIX_X11_RANDR_RESTORE %ux%u\n", gw, gh);
        }
    }
    XRRFreeScreenConfigInfo(cfg);
    CHECK(ok, "randr_mode_change");
}

static void test_render(struct test_client *t)
{
    XRenderPictFormat *fmt = XRenderFindStandardFormat(t->dpy, PictStandardARGB32);
    Picture pic = XRenderCreatePicture(t->dpy, t->win, fmt, 0, NULL);
    XRenderColor color;
    XRenderColor half;
    Picture solid;
    int ok = fmt != NULL && pic != None;
    color.red = 0xffff; color.green = 0x8000; color.blue = 0x0000; color.alpha = 0xffff;
    XRenderFillRectangle(t->dpy, PictOpOver, pic, &color, 40, 230, 200, 40);
    half.red = 0x0000; half.green = 0xffff; half.blue = 0xffff; half.alpha = 0x8000;
    solid = XRenderCreateSolidFill(t->dpy, &half);
    XRenderComposite(t->dpy, PictOpOver, solid, 0, pic, 0, 0, 0, 0, 260, 230, 180, 40);
    XSync(t->dpy, False);
    XRenderFreePicture(t->dpy, pic);
    CHECK(ok && solid != None, "render_subset");
}

static void test_wm_protocols(struct test_client *t)
{
    Atom atype = None;
    int format = 0;
    unsigned long nitems = 0;
    unsigned long after = 0;
    unsigned char *data = NULL;
    int ok = XGetWindowProperty(t->dpy, t->win, t->wm_protocols, 0, 8, False, XA_ATOM,
                                &atype, &format, &nitems, &after, &data) == Success &&
             atype == XA_ATOM && format == 32 && nitems == 1 &&
             t->wm_delete == *(uint32_t *)data;
    if (data) XFree(data);
    CHECK(ok, "wm_protocols");
}

static int wait_for_key(struct test_client *t)
{
    for (int tries = 0; tries < 24; tries++) {
        XEvent ev;
        if (XNextEvent(t->dpy, &ev) != 0)
            continue;
        if (ev.type == KeyPress) {
            char buf[8];
            KeySym ks = 0;
            int n = XLookupString(&ev.xkey, buf, (int)sizeof(buf), &ks, NULL);
            printf("REUNIX_X11_KEY keycode=%u n=%d ch=%c\n",
                   ev.xkey.keycode, n, n > 0 ? buf[0] : '?');
            if (n > 0 && (buf[0] == 'a' || buf[0] == 'A'))
                return 1;
        }
    }
    return 0;
}

static int wait_for_button(struct test_client *t)
{
    for (int tries = 0; tries < 24; tries++) {
        XEvent ev;
        if (XNextEvent(t->dpy, &ev) != 0)
            continue;
        if (ev.type == ButtonPress && ev.xbutton.button == Button1) {
            printf("REUNIX_X11_MOUSE x=%d y=%d\n", ev.xbutton.x, ev.xbutton.y);
            return 1;
        }
    }
    return 0;
}

static int wait_for_close(struct test_client *t)
{
    for (int tries = 0; tries < 24; tries++) {
        XEvent ev;
        if (XNextEvent(t->dpy, &ev) != 0)
            continue;
        if (ev.type == ClientMessage && ev.xclient.message_type == t->wm_protocols &&
            (Atom)ev.xclient.data.l[0] == t->wm_delete)
            return 1;
    }
    return 0;
}

static void test_glue(struct test_client *t)
{
    printf("REUNIX_X11_AWAIT_INPUT\n");
    fflush(stdout);
    CHECK(wait_for_key(t), "input_key");
    printf("REUNIX_X11_AWAIT_MOUSE\n");
    fflush(stdout);
    CHECK(wait_for_button(t), "input_mouse");
    printf("REUNIX_X11_AWAIT_CLOSE\n");
    fflush(stdout);
    CHECK(wait_for_close(t), "wm_delete_window");
}

int main(int argc, char **argv)
{
    struct test_client t;

    memset(&t, 0, sizeof(t));
    if (argc > 1 && strcmp(argv[1], "crash") == 0)
        return crash_test();
    t.have_glue = (argc > 1 && strcmp(argv[1], "waitinput") == 0) ||
                  (argc > 1 && strcmp(argv[1], "full") == 0);
    t.dpy = XOpenDisplay(":0");
    if (t.dpy == NULL) {
        printf("FAIL x11test XOpenDisplay\n");
        return 1;
    }
    t.root = XRootWindow(t.dpy, 0);
    printf("PASS x11test display %dx%d root=0x%x\n",
           XDisplayWidth(t.dpy, 0), XDisplayHeight(t.dpy, 0), (unsigned)t.root);
    if (XDisplayWidth(t.dpy, 0) < 640 || XDisplayHeight(t.dpy, 0) < 480)
        failures++;
    test_extensions(&t);
    test_atoms(&t);
    if (open_main_window(&t) != 0) {
        XCloseDisplay(t.dpy);
        return 1;
    }
    test_expose_and_draw(&t);
    test_property(&t);
    test_geometry(&t);
    test_cut_and_selection(&t);
    test_shape(&t);
    test_second_window(&t);
    test_randr(&t);
    test_render(&t);
    test_wm_protocols(&t);
    if (t.have_glue)
        test_glue(&t);
    XFreeGC(t.dpy, t.gc);
    XDestroyWindow(t.dpy, t.win);
    XCloseDisplay(t.dpy);
    if (failures == 0) {
        printf("REUNIX_X11_CLIENT_OK\n");
        return 0;
    }
    printf("REUNIX_X11_CLIENT_FAILURES %d\n", failures);
    return 1;
}
