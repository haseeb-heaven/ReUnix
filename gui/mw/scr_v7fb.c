/*
 * ReUnix screen driver for Microwindows on the V7/x86 framebuffer.
 *
 * Microwindows renders into its own screen surface.  The ReUnix session
 * host receives the damaged rectangle through the update callback and
 * blits it to /dev/fb0 with REUNIX_FB_IOCTL_BLIT_RECT.
 *
 * ReUnix project code; not part of original Research Unix V7.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "device.h"
#include "genfont.h"
#include "genmem.h"
#include "fb.h"

#if MWPIXEL_FORMAT != MWPF_TRUECOLORARGB
#error "scr_v7fb expects MWPF_TRUECOLORARGB"
#endif

typedef void (*v7fb_update_fn)(void *context, unsigned int *pixels, int stride_pixels, int x,
                               int y, int width, int height);

static PSD v7fb_psd;
static v7fb_update_fn v7fb_update_cb;
static void *v7fb_update_ctx;
static MWCOORD update_min_x, update_min_y, update_max_x, update_max_y;

static void v7fb_commit(PSD psd, MWCOORD x, MWCOORD y, MWCOORD width, MWCOORD height);

void v7fb_screen_set_update_callback(v7fb_update_fn callback, void *context)
{
    v7fb_update_cb = callback;
    v7fb_update_ctx = context;
}

/* Present a rectangle that was drawn without an Update() call, such as the
 * software mouse cursor. */
void v7fb_screen_present_area(int x, int y, int width, int height)
{
    if (v7fb_psd != NULL)
        v7fb_commit(v7fb_psd, x, y, width, height);
}

static void v7fb_commit(PSD psd, MWCOORD x, MWCOORD y, MWCOORD width, MWCOORD height)
{
    MWCOORD end_x = x + width;
    MWCOORD end_y = y + height;

    if (psd == NULL || psd->addr == NULL || width <= 0 || height <= 0)
        return;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (end_x > psd->xres)
        end_x = psd->xres;
    if (end_y > psd->yres)
        end_y = psd->yres;
    if (end_x <= x || end_y <= y)
        return;
    if (v7fb_update_cb != NULL) {
        v7fb_update_cb(v7fb_update_ctx, (unsigned int *)psd->addr,
                       psd->pitch / (int)sizeof(unsigned int), x, y, end_x - x, end_y - y);
    }
}

static PSD v7fb_open(PSD psd)
{
    if (!gen_initpsd(psd, MWPIXEL_FORMAT, SCREEN_WIDTH, SCREEN_HEIGHT, PSF_SCREEN))
        return NULL;
    psd->flags |= PSF_DELAYUPDATE;
    psd->flags |= PSF_CANTBLOCK;
    psd->addr = (unsigned char *)malloc(psd->size);
    if (psd->addr == NULL)
        return NULL;
    memset(psd->addr, 0, psd->size);
    psd->flags |= PSF_ADDRMALLOC;

    update_min_x = update_min_y = MAX_MWCOORD;
    update_max_x = update_max_y = MIN_MWCOORD;
    v7fb_psd = psd;
    return psd;
}

static void v7fb_close(PSD psd)
{
    if (psd != NULL && psd->addr != NULL) {
        free(psd->addr);
        psd->addr = NULL;
    }
    v7fb_psd = NULL;
}

static void v7fb_setpalette(PSD psd, int first, int count, MWPALENTRY *pal)
{
    (void)psd;
    (void)first;
    (void)count;
    (void)pal;
}

static int v7fb_preselect(PSD psd)
{
    if (psd != NULL && update_max_x >= 0 && update_max_y >= 0) {
        v7fb_commit(psd, update_min_x, update_min_y, update_max_x - update_min_x + 1,
                    update_max_y - update_min_y + 1);
    }
    update_min_x = update_min_y = MAX_MWCOORD;
    update_max_x = update_max_y = MIN_MWCOORD;
    return 0;
}

static void v7fb_update(PSD psd, MWCOORD x, MWCOORD y, MWCOORD width, MWCOORD height)
{
    if (psd == NULL || width <= 0 || height <= 0)
        return;
    if ((psd->flags & PSF_DELAYUPDATE) != 0) {
        if (x < update_min_x)
            update_min_x = x;
        if (y < update_min_y)
            update_min_y = y;
        if (x + width - 1 > update_max_x)
            update_max_x = x + width - 1;
        if (y + height - 1 > update_max_y)
            update_max_y = y + height - 1;
    } else {
        v7fb_commit(psd, x, y, width, height);
    }
}

SCREENDEVICE scrdev = {
    0, 0, 0, 0, 0, 0, 0, NULL, 0, NULL, 0, 0, 0, 0, 0, 0,
    gen_fonts,
    v7fb_open,
    v7fb_close,
    v7fb_setpalette,
    gen_getscreeninfo,
    gen_allocatememgc,
    gen_mapmemgc,
    gen_freememgc,
    gen_setportrait,
    v7fb_update,
    v7fb_preselect
};
