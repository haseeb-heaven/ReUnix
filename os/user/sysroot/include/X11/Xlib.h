/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_X11_XLIB_H
#define _TRUEUNIX_X11_XLIB_H

#include <X11/X.h>
#include <stddef.h>

typedef struct _XDisplay Display;
typedef struct _XVisual Visual;
typedef struct _XGC *GC;
typedef uint32_t KeySym;
typedef uint8_t KeyCode;

typedef struct {
    int type;
    uint32_t serial;
    Bool send_event;
    Display *display;
    Window window;
} XAnyEvent;

typedef struct {
    int type;
    uint32_t serial;
    Bool send_event;
    Display *display;
    Window window;
    Window root;
    Window subwindow;
    Time time;
    int x, y;
    int x_root, y_root;
    unsigned int state;
    unsigned int keycode;
    Bool same_screen;
} XKeyEvent;

typedef struct {
    int type;
    uint32_t serial;
    Bool send_event;
    Display *display;
    Window window;
    Window root;
    Window subwindow;
    Time time;
    int x, y;
    int x_root, y_root;
    unsigned int state;
    unsigned int button;
    Bool same_screen;
} XButtonEvent;

typedef struct {
    int type;
    uint32_t serial;
    Bool send_event;
    Display *display;
    Window window;
    Window root;
    Window subwindow;
    Time time;
    int x, y;
    int x_root, y_root;
    unsigned int state;
    char is_hint;
    Bool same_screen;
} XMotionEvent;

typedef struct {
    int type;
    uint32_t serial;
    Bool send_event;
    Display *display;
    Window window;
    int x, y;
    int width, height;
    int count;
} XExposeEvent;

typedef struct {
    int type;
    uint32_t serial;
    Bool send_event;
    Display *display;
    Window event;
    Window window;
    int x, y;
    int width, height;
    int border_width;
    Window above;
    Bool override_redirect;
} XConfigureEvent;

typedef struct {
    int type;
    uint32_t serial;
    Bool send_event;
    Display *display;
    Window window;
    Atom atom;
    Time time;
    int state;
} XPropertyEvent;

typedef union _XEvent {
    int type;
    XAnyEvent xany;
    XKeyEvent xkey;
    XButtonEvent xbutton;
    XMotionEvent xmotion;
    XExposeEvent xexpose;
    XConfigureEvent xconfigure;
    XPropertyEvent xproperty;
    int32_t pad[24];
} XEvent;

typedef struct {
    uint32_t function;
    uint32_t plane_mask;
    uint32_t foreground;
    uint32_t background;
    int line_width;
} XGCValues;

Display *XOpenDisplay(const char *display_name);
int XCloseDisplay(Display *display);
int XDefaultScreen(Display *display);
Window XRootWindow(Display *display, int screen_number);
uint32_t XBlackPixel(Display *display, int screen_number);
uint32_t XWhitePixel(Display *display, int screen_number);
int XDisplayWidth(Display *display, int screen_number);
int XDisplayHeight(Display *display, int screen_number);

Window XCreateSimpleWindow(Display *display, Window parent,
                           int x, int y,
                           unsigned int width, unsigned int height,
                           unsigned int border_width,
                           uint32_t border, uint32_t background);
int XMapWindow(Display *display, Window w);
int XUnmapWindow(Display *display, Window w);
int XDestroyWindow(Display *display, Window w);
int XMoveWindow(Display *display, Window w, int x, int y);
int XResizeWindow(Display *display, Window w, unsigned int width, unsigned int height);
int XStoreName(Display *display, Window w, const char *window_name);
int XSelectInput(Display *display, Window w, int32_t event_mask);
int XClearWindow(Display *display, Window w);

GC XCreateGC(Display *display, Drawable d, uint32_t valuemask, XGCValues *values);
int XFreeGC(Display *display, GC gc);
int XSetForeground(Display *display, GC gc, uint32_t foreground);
int XSetBackground(Display *display, GC gc, uint32_t background);
int XFillRectangle(Display *display, Drawable d, GC gc,
                   int x, int y, unsigned int width, unsigned int height);
int XDrawRectangle(Display *display, Drawable d, GC gc,
                   int x, int y, unsigned int width, unsigned int height);
int XDrawLine(Display *display, Drawable d, GC gc,
              int x1, int y1, int x2, int y2);
int XDrawString(Display *display, Drawable d, GC gc,
                int x, int y, const char *string, int length);

int XPending(Display *display);
int XNextEvent(Display *display, XEvent *event_return);
int XFlush(Display *display);
int XSync(Display *display, Bool discard);
Atom XInternAtom(Display *display, const char *atom_name, Bool only_if_exists);
KeySym XLookupKeysym(XKeyEvent *key_event, int index);
int XLookupString(XKeyEvent *event_struct, char *buffer_return,
                  int bytes_buffer, KeySym *keysym_return, void *status_in_out);

typedef struct {
    Display *display;
    int width;
    int height;
    int depth;
} Screen;

#define DefaultScreen(dpy) XDefaultScreen(dpy)
#define RootWindow(dpy, scr) XRootWindow(dpy, scr)
#define DisplayString(dpy) "trueunix:0"
#define DefaultDepth(dpy, scr) 24
#define WidthOfScreen(s) ((s)->width)
#define HeightOfScreen(s) ((s)->height)

int XChangeProperty(Display *display, Window w, Atom property, Atom type,
                    int format, int mode, const unsigned char *data, int nelements);
int XGetWindowProperty(Display *display, Window w, Atom property,
                       long long_offset, long long_length, Bool del, Atom req_type,
                       Atom *actual_type_return, int *actual_format_return,
                       unsigned long *nitems_return, unsigned long *bytes_after_return,
                       unsigned char **prop_return);
int XFree(void *data);
int XInternAtoms(Display *display, char **names, int count, Bool only_if_exists,
                 Atom *atoms_return);
Pixmap XCreatePixmap(Display *display, Drawable d, unsigned int width,
                    unsigned int height, unsigned int depth);
int XSetCloseDownMode(Display *display, int close_mode);
int XKillClient(Display *display, XID resource);
int XGrabServer(Display *display);
int XUngrabServer(Display *display);
int XSetWindowBackgroundPixmap(Display *display, Window w, Pixmap pixmap);
int XGetGeometry(Display *display, Drawable d, Window *root_return, int *x_return,
                 int *y_return, unsigned int *width_return, unsigned int *height_return,
                 unsigned int *border_width_return, unsigned int *depth_return);

#endif
