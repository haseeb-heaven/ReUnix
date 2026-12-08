/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_NUKLEAR_H
#define UDE_NUKLEAR_H

#include <stdint.h>

#include "ude/ude_event.h"
#include "ude/ude_platform.h"
#include "ude/ude_fb.h"

/* Forward declare Nuklear context (single-header library). */
typedef struct nk_context nk_context;

/*
 * Nuklear overlay controller.
 *
 * Owns one Nuklear context wired to the desktop framebuffer via the rawfb
 * backend. Renders Nuklear widgets into a scissored sub-region for interactive
 * overlay dialogs (lock screen, quick settings, search, devices).
 *
 * Custom (non-interactive) overlays — overview thumbnails, notification list,
 * clipboard list, task switcher — keep their hand-rolled ude_fb_* rendering.
 */
typedef struct ude_nuklear {
    nk_context *ctx;
    ude_framebuffer *framebuffer;
    int fb_width;
    int fb_height;
    void *font_fallback;
} ude_nuklear;

/*
 * Initialize the Nuklear overlay controller.
 *
 * `framebuffer` must be a valid UDE framebuffer whose backing store lives for
 * the lifetime of the controller. `font_memory` is a scratch buffer Nuklear
 * uses for its baked font atlas; it must be at least 64 KiB.
 *
 * Returns false if Nuklear fails to initialize (e.g. font baking error).
 */
bool ude_nuklear_init(ude_nuklear *nk, ude_framebuffer *framebuffer,
                       void *font_memory, size_t font_memory_capacity);

/*
 * Shut down the Nuklear overlay controller and free its context.
 */
void ude_nuklear_shutdown(ude_nuklear *nk);

/*
 * Push one UDE event into the Nuklear input queue.
 *
 * Coordinates are in desktop framebuffer space (not scissored region space).
 */
void ude_nuklear_push_event(ude_nuklear *nk, const ude_event *event);

/*
 * Render Nuklear widgets into `region` of the desktop framebuffer.
 *
 * The region is clipped to the framebuffer bounds. Call this after laying out
 * Nuklear widgets with ude_nuklear_layout_* helpers.
 *
 * Only the pixels inside `region` are touched; the surrounding framebuffer is
 * left untouched (the caller should have already cleared/filled the region
 * background with ude_fb_* calls if desired).
 */
void ude_nuklear_render(ude_nuklear *nk, ude_rect region);

/*
 * Layout helpers — thin wrappers around Nuklear immediate-mode widgets.
 *
 * These are called between ude_nuklear_push_event (for the current frame's
 * input) and ude_nuklear_render. They use the Nuklear context's internal
 * layout state.
 */

/* Push a panel background into `region` and start a layout window. */
bool ude_nuklear_begin_panel(ude_nuklear *nk, const char *title, ude_rect region);

/* End the current panel. */
void ude_nuklear_end_panel(ude_nuklear *nk);

/* A labeled toggle (on/off). `value` is updated in place. */
bool ude_nuklear_check(ude_nuklear *nk, const char *label, bool *value);

/* A labeled button. Returns true on the frame the button is pressed. */
bool ude_nuklear_button(ude_nuklear *nk, const char *label);

/* A labeled text input. `buffer` holds the current text; `capacity` is its size. */
void ude_nuklear_input(ude_nuklear *nk, const char *label, char *buffer,
                        size_t capacity);

/* Set dynamic row height and column count. */
void ude_nuklear_row(ude_nuklear *nk, float height, int columns);

/* Integer slider widget. Returns true when value changes. */
bool ude_nuklear_slider_int(ude_nuklear *nk, int min_val, int *value, int max_val, int step);

/* Progress bar widget (0..max_val). */
void ude_nuklear_progress(ude_nuklear *nk, size_t *value, size_t max_val);

/* A labeled static text line (no interaction). */
void ude_nuklear_label(ude_nuklear *nk, const char *text);

/* A horizontal separator line. */
void ude_nuklear_separator(ude_nuklear *nk);

#endif
