/* ReUnix project code; not part of original Research Unix V7.
 * RandR extension client API (1.0 screen configuration + 1.2 CRTC subset). */
#ifndef _TRUEUNIX_X11_EXTENSIONS_XRANDR_H
#define _TRUEUNIX_X11_EXTENSIONS_XRANDR_H

#include <X11/Xlib.h>

#define RR_Rotate_0  1
#define RR_Rotate_90 2
#define RR_Rotate_180 4
#define RR_Rotate_270 8

typedef unsigned short SizeID;
typedef unsigned short SubpixelOrder;

typedef struct {
    int width;
    int height;
    int mwidth;
    int mheight;
} XRRScreenSize;

struct _XRRScreenConfiguration {
    Display *dpy;
    Window root;
    int nSizes;
    XRRScreenSize *sizes;
    SizeID current_size;
    Rotation rotation;
    int rate;
};

struct _XRRModeInfo {
    RRMode id;
    unsigned int width;
    unsigned int height;
    unsigned long dotClock;
    unsigned int hSyncStart;
    unsigned int hSyncEnd;
    unsigned int hTotal;
    unsigned int hSkew;
    unsigned int vSyncStart;
    unsigned int vSyncEnd;
    unsigned int vTotal;
    char *name;
    unsigned int nameLength;
    unsigned long modeFlags;
};

typedef struct {
    Time timestamp;
    int x;
    int y;
    unsigned int width;
    unsigned int height;
    RRMode mode;
    Rotation rotation;
    Rotation rotations;
    int nOutput;
    RROutput *outputs;
    int nPossibleOutput;
    RROutput *possible;
} XRRCrtcInfo;

typedef struct {
    Time timestamp;
    Time configTimestamp;
    int nCrtc;
    RRCrtc *crtcs;
    int nOutput;
    RROutput *outputs;
    int nMode;
    XRRModeInfo *modes;
} XRRScreenResources;

Bool XRRQueryExtension(Display *display, int *event_base_return, int *error_base_return);
Status XRRQueryVersion(Display *display, int *major_version_return, int *minor_version_return);

XRRScreenConfiguration *XRRGetScreenInfo(Display *display, Window window);
XRRScreenSize *XRRConfigSizes(XRRScreenConfiguration *config, int *nSizes);
SizeID XRRConfigCurrentConfiguration(XRRScreenConfiguration *config, Rotation *rotation);
int XRRConfigCurrentRate(XRRScreenConfiguration *config);
void XRRFreeScreenConfigInfo(XRRScreenConfiguration *config);
Status XRRSetScreenConfig(Display *display, XRRScreenConfiguration *config, Drawable draw,
                          int size_index, Rotation rotation, Time timestamp);
Status XRRSetScreenConfigAndRate(Display *display, XRRScreenConfiguration *config,
                                 Drawable draw, int size_index, Rotation rotation,
                                 int rate, Time timestamp);
XRRScreenSize *XRRSizes(Display *display, int screen_number, int *nsizes);

XRRScreenResources *XRRGetScreenResources(Display *display, Window window);
XRRScreenResources *XRRGetScreenResourcesCurrent(Display *display, Window window);
void XRRFreeScreenResources(XRRScreenResources *resources);
XRRCrtcInfo *XRRGetCrtcInfo(Display *display, XRRScreenResources *resources, RRCrtc crtc);
void XRRFreeCrtcInfo(XRRCrtcInfo *crtc_info);
Status XRRSetCrtcConfig(Display *display, XRRScreenResources *resources, RRCrtc crtc,
                        Time timestamp, int x, int y, RRMode mode, Rotation rotation,
                        RROutput *outputs, int noutputs);

#endif
