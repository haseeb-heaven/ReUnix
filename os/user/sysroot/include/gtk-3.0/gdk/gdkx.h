/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GDKX_H
#define _TRUEUNIX_GDKX_H

#include <gdk/gdk.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>

Display *gdk_x11_display_get_xdisplay(GdkDisplay *display);
Atom gdk_x11_get_xatom_by_name(const gchar *atom_name);
int gdk_x11_screen_get_screen_number(GdkScreen *screen);
Screen *gdk_x11_screen_get_xscreen(GdkScreen *screen);
int gdk_x11_display_error_trap_push(GdkDisplay *display);
int gdk_x11_display_error_trap_pop(GdkDisplay *display);
int gdk_x11_display_error_trap_pop_ignored(GdkDisplay *display);
void gdk_x11_display_grab(GdkDisplay *display);
void gdk_x11_display_ungrab(GdkDisplay *display);
guint32 gdk_x11_get_server_time(GdkWindow *window);
guint32 gdk_x11_display_get_user_time(GdkDisplay *display);
Window gdk_x11_window_get_xid(GdkWindow *window);

#define GDK_DISPLAY_XDISPLAY(d) gdk_x11_display_get_xdisplay((d))
#define GDK_SCREEN_XDISPLAY(s)  GDK_DISPLAY_XDISPLAY(gdk_screen_get_display(s))
#define GDK_WINDOW_XID(w)       gdk_x11_window_get_xid(w)
#define GDK_WINDOW_XDISPLAY(w)  GDK_SCREEN_XDISPLAY(gdk_window_get_screen(w))
#define GDK_VISUAL_XVISUAL(v)   ((Visual *)NULL)
#define GDK_SCREEN_XNUMBER(s)   gdk_x11_screen_get_screen_number(s)
#define GDK_IS_X11_DISPLAY(d)   ((d) != NULL)
#define GDK_IS_X11_SCREEN(s)    ((s) != NULL)
#define GDK_IS_X11_WINDOW(w)    ((w) != NULL)

#endif
