/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GDKX_H
#define _TRUEUNIX_GDKX_H

#include <gdk/gdk.h>
#include <X11/Xlib.h>

Display *gdk_x11_display_get_xdisplay(GdkDisplay *display);

#endif
