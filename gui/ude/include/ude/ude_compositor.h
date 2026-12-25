/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_COMPOSITOR_H
#define UDE_COMPOSITOR_H

#include <stdbool.h>

#include "ude/ude_fb.h"
#include "ude/ude_theme.h"
#include "ude/ude_types.h"
#include "ude/ude_wm.h"

#define UDE_MAX_DAMAGE_REGIONS 64

typedef void (*ude_compositor_background_function)(void *context, ude_framebuffer *framebuffer,
                                                   ude_rect area);
typedef void (*ude_compositor_overlay_function)(void *context, ude_framebuffer *framebuffer);

typedef struct ude_compositor {
    ude_framebuffer *framebuffer;
    ude_window_manager *windows;
    const ude_theme *theme;
    ude_rect damage_regions[UDE_MAX_DAMAGE_REGIONS];
    int damage_count;
    bool full_redraw;
    int frame_count;
    ude_compositor_background_function draw_background;
    void *background_context;
    ude_compositor_overlay_function draw_overlay;
    void *overlay_context;
    ude_rect clip;
    bool has_clip;
} ude_compositor;

void ude_compositor_init(ude_compositor *compositor, ude_framebuffer *framebuffer,
                         ude_window_manager *windows, const ude_theme *theme);
void ude_compositor_set_background(ude_compositor *compositor,
                                   ude_compositor_background_function draw_background,
                                   void *context);
void ude_compositor_set_overlay(ude_compositor *compositor,
                                ude_compositor_overlay_function draw_overlay, void *context);
void ude_compositor_invalidate_all(ude_compositor *compositor);
void ude_compositor_set_clip(ude_compositor *compositor, ude_rect clip);void ude_compositor_mark_damage(ude_compositor *compositor, ude_rect rectangle);
int ude_compositor_damage_count(const ude_compositor *compositor);
void ude_compositor_render(ude_compositor *compositor);
void ude_compositor_draw_window_frame(ude_compositor *compositor, ude_window *window);

#endif
