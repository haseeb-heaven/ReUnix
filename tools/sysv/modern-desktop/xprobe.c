/* ReUnix project code; probe X11 server version, extensions, depths, visuals (C89). */
#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

static void tryext(Display *d, const char *name)
{
    int op;
    int ev;
    int err;
    int r = XQueryExtension(d, name, &op, &ev, &err);
    printf("EXT %-16s %s", name, r ? "present" : "absent");
    if (r) printf(" (opcode %d)", op);
    printf("\n");
}

int main(int argc, char **argv)
{
    Display *d;
    int i;
    int k;
    int n;
    char **exts;
    int *depths;
    XVisualInfo tmpl;
    XVisualInfo *vis;
    (void)argc; (void)argv;
    d = XOpenDisplay(NULL);
    if (!d) { printf("XPROBE: cannot open display\n"); return 1; }
    printf("XPROBE vendor=%s release=%d protocol=%d.%d\n",
           XServerVendor(d), XVendorRelease(d),
           XProtocolVersion(d), XProtocolRevision(d));
    printf("XPROBE display=%s screens=%d\n", DisplayString(d), ScreenCount(d));
    for (i = 0; i < ScreenCount(d); i++) {
        Screen *s = ScreenOfDisplay(d, i);
        Visual *dv = DefaultVisual(d, i);
        printf("SCREEN %d %dx%d depth=%d rootdepth=%d white=%lx black=%lx\n",
               i, s->width, s->height, DefaultDepth(d, i),
               s->root_depth, s->white_pixel, s->black_pixel);
        printf("SCREEN %d default_visual class=%d red=%lx green=%lx blue=%lx\n",
               i, dv->class, dv->red_mask, dv->green_mask, dv->blue_mask);
        depths = XListDepths(d, i, &k);
        if (depths) {
            printf("DEPTHS");
            for (n = 0; n < k; n++) printf(" %d", depths[n]);
            printf("\n");
            XFree(depths);
        }
        tmpl.screen = i;
        vis = XGetVisualInfo(d, VisualScreenMask, &tmpl, &n);
        printf("VISUALS count=%d\n", n);
        for (k = 0; k < n; k++)
            printf("  VISUAL id=0x%lx class=%d red=%lx green=%lx blue=%lx\n",
                   vis[k].visualid, vis[k].visual->class,
                   vis[k].visual->red_mask, vis[k].visual->green_mask, vis[k].visual->blue_mask);
        if (vis) XFree(vis);
    }
    n = 0;
    exts = XListExtensions(d, &n);
    printf("XPROBE extension_count=%d\n", n);
    if (exts) {
        for (i = 0; i < n; i++) printf("LIST %s\n", exts[i]);
        XFreeExtensionList(exts);
    }
    tryext(d, "RENDER");
    tryext(d, "XFIXES");
    tryext(d, "XCAST");
    tryext(d, "Composite");
    tryext(d, "RANDR");
    tryext(d, "SHAPE");
    tryext(d, "MIT-SHM");
    tryext(d, "XTEST");
    tryext(d, "XInputExtension");
    tryext(d, "BIG-REQUESTS");
    tryext(d, "XC-MISC");
    tryext(d, "SECURITY");
    tryext(d, "XINERAMA");
    printf("XPROBE done\n");
    XCloseDisplay(d);
    return 0;
}
