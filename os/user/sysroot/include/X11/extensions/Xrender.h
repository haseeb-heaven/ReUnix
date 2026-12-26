/* ReUnix project code; not part of original Research Unix V7.
 * RENDER extension client API (solid fills, pictures and composite subset). */
#ifndef _TRUEUNIX_X11_EXTENSIONS_XRENDER_H
#define _TRUEUNIX_X11_EXTENSIONS_XRENDER_H

#include <X11/Xlib.h>

#define PictStandardARGB32 0
#define PictStandardRGB24  1
#define PictStandardA8     2
#define PictStandardA4     3
#define PictStandardA1     4

#define PictOpClear 0
#define PictOpSrc   1
#define PictOpDst   2
#define PictOpOver  3
#define PictOpIn    4
#define PictOpOut   5
#define PictOpAtop  6
#define PictOpXor   7

#define CPRepeat    (1 << 0)
#define CPAlphaMap  (1 << 1)
#define CPAlphaXOrigin (1 << 2)
#define CPAlphaYOrigin (1 << 3)
#define CPClipXOrigin (1 << 4)
#define CPClipYOrigin (1 << 5)
#define CPClipMask    (1 << 6)
#define CPGraphicsExposure (1 << 7)
#define CPSubwindowMode (1 << 8)
#define CPPolyEdge    (1 << 9)
#define CPPolyMode    (1 << 10)
#define CPDither      (1 << 11)
#define CPComponentAlpha (1 << 12)

typedef struct {
    unsigned short red;
    unsigned short green;
    unsigned short blue;
    unsigned short alpha;
} XRenderColor;

typedef struct {
    XID id;
    int type;
    int depth;
} XRenderPictFormat;

typedef struct {
    long mask;
    unsigned long *params;
} XRenderPictureAttributes;

Bool XRenderQueryExtension(Display *display, int *event_base, int *error_base);
Status XRenderQueryVersion(Display *display, int *major, int *minor);
int XRenderFindVisualFormat(Display *display, void *visual, XRenderPictFormat **fmt);
XRenderPictFormat *XRenderFindStandardFormat(Display *display, int format);
Picture XRenderCreatePicture(Display *display, Drawable drawable, XRenderPictFormat *format,
                             unsigned long valuemask, XRenderPictureAttributes *attributes);
void XRenderFreePicture(Display *display, Picture picture);
Picture XRenderCreateSolidFill(Display *display, const XRenderColor *color);
void XRenderFillRectangle(Display *display, int op, Picture dst, const XRenderColor *color,
                          int x, int y, unsigned int width, unsigned int height);
void XRenderComposite(Display *display, int op, Picture src, Picture mask, Picture dst,
                      int src_x, int src_y, int mask_x, int mask_y,
                      int dst_x, int dst_y, unsigned int width, unsigned int height);

#endif
