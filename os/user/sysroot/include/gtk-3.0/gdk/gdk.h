/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GDK_H
#define _TRUEUNIX_GDK_H

#include <glib.h>
#include <cairo.h>

typedef struct _GdkDisplay GdkDisplay;
typedef struct _GdkWindow GdkWindow;

typedef struct {
    int type;
    GdkWindow *window;
    gint x;
    gint y;
    guint state;
    guint button;
    guint keyval;
} GdkEvent;

GdkDisplay *gdk_display_get_default(void);

#endif
