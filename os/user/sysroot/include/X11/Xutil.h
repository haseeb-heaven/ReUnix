/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_X11_XUTIL_H
#define _TRUEUNIX_X11_XUTIL_H

#include <X11/Xlib.h>

typedef struct {
    int32_t flags;
    int x, y;
    int width, height;
    int min_width, min_height;
    int max_width, max_height;
} XSizeHints;

#endif
