/* ReUnix project code; not part of original Research Unix V7. */

/*
 * Nuklear overlay controller implementation.
 *
 * Uses a single Nuklear context for interactive overlay dialogs (lock screen,
 * quick settings, search, devices). Renders Nuklear's command list with ude_fb_*
 * calls so the existing framebuffer pipeline (fb.c, compositor.c) is reused for
 * drawing primitives, and sub-region clipping is handled by ude_fb_fill_rect_clipped.
 *
 * One shared nk_context owns all overlay widget state. Input focus is managed
 * explicitly: only the topmost open overlay receives UDE events.
 */

#define NDEBUG
#define NK_ASSERT(expr) ((void)(expr))
#define NK_IMPLEMENTATION

#include "nuklear.h"
#include "ude/ude_nuklear.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ude/ude_fb.h"
#include "ude/ude_font.h"

/* ----------------------------------------------------------------------
 * Global user font & bounded context memory — shared across host and V7.
 * ---------------------------------------------------------------------- */

static struct nk_user_font ude_nk_user_font;
static uint8_t ude_nk_pool[16 * 1024];

static float ude_nk_text_width_cb(nk_handle handle, float height, const char *text, int len)
{
    char buf[128];
    int copy_len;

    (void)handle;
    (void)height;
    if (text == NULL || len <= 0)
        return 0.0f;
    copy_len = len < (int)sizeof(buf) - 1 ? len : (int)sizeof(buf) - 1;
    memcpy(buf, text, (size_t)copy_len);
    buf[copy_len] = '\0';
    return (float)ude_font_text_width(buf, 1);
}

/* ----------------------------------------------------------------------
 * Command-list renderer — iterates Nuklear's draw commands and emits ude_fb_*
 * calls. Text is rendered with the existing bitmap font at scale 1 to stay
 * consistent with the rest of the desktop.
 *
 * Scissor commands update the active clip rect so subsequent draws are
 * clipped to the overlay region.
 * ---------------------------------------------------------------------- */

struct ude_nk_clip {
    int x, y, w, h;
    bool active;
};

static struct ude_nk_clip ude_nk_clip_state;

static void ude_nk_apply_clip(int x, int y, int w, int h)
{
    ude_nk_clip_state.x = x;
    ude_nk_clip_state.y = y;
    ude_nk_clip_state.w = w;
    ude_nk_clip_state.h = h;
    ude_nk_clip_state.active = true;
}

static ude_rect ude_nk_current_clip(void)
{
    ude_rect r;

    if (!ude_nk_clip_state.active) {
        r.x = 0;
        r.y = 0;
        r.width = 0;
        r.height = 0;
        return r;
    }
    r.x = ude_nk_clip_state.x;
    r.y = ude_nk_clip_state.y;
    r.width = ude_nk_clip_state.w;
    r.height = ude_nk_clip_state.h;
    return r;
}

static ude_color nk_color_to_ude(struct nk_color c)
{
    ude_color r;

    r.red = (uint8_t)c.r;
    r.green = (uint8_t)c.g;
    r.blue = (uint8_t)c.b;
    return r;
}

static void ude_nk_render_commands(ude_nuklear *nk, ude_rect region)
{
    const struct nk_command *cmd;

    ude_nk_clip_state.active = false;

    /*
     * Set the initial scissor to the overlay region so all Nuklear draws are
     * clipped to it. Nuklear's own NK_COMMAND_SCISSOR commands will update
     * this as widgets render.
     */
    ude_nk_apply_clip((int)region.x, (int)region.y,
                      (int)region.width, (int)region.height);

    nk_foreach(cmd, nk->ctx) {
        switch (cmd->type) {
        case NK_COMMAND_NOP:
            break;

        case NK_COMMAND_SCISSOR: {
            const struct nk_command_scissor *s =
                (const struct nk_command_scissor *)cmd;
            int sx = (int)s->x;
            int sy = (int)s->y;
            int sw = (int)s->w;
            int sh = (int)s->h;

            /*
             * Clamp to the overlay region so Nuklear can't draw outside the
             * dialog bounds even if its internal scissor computation is wider.
             */
            if (sx < region.x)
                sx = (int)region.x;
            if (sy < region.y)
                sy = (int)region.y;
            if (sx + sw > region.x + region.width)
                sw = (int)region.width - (sx - (int)region.x);
            if (sy + sh > region.y + region.height)
                sh = (int)region.height - (sy - (int)region.y);
            if (sw > 0 && sh > 0)
                ude_nk_apply_clip(sx, sy, sw, sh);
            break;
        }

        case NK_COMMAND_LINE: {
            const struct nk_command_line *l =
                (const struct nk_command_line *)cmd;
            ude_color col = nk_color_to_ude(l->color);
            int x0 = (int)l->begin.x;
            int y0 = (int)l->begin.y;
            int x1 = (int)l->end.x;
            int y1 = (int)l->end.y;

            if (x0 == x1 && y0 != y1) {
                /* Vertical line. */
                int top = y0 < y1 ? y0 : y1;
                int bottom = y0 < y1 ? y1 : y0;
                for (int y = top; y <= bottom; y++) {
                    ude_fb_fill_rect_clipped(nk->framebuffer,
                        ude_rect_make(x0, y, 1, 1),
                        ude_nk_current_clip(), col);
                }
            } else if (y0 == y1 && x0 != x1) {
                /* Horizontal line. */
                int left = x0 < x1 ? x0 : x1;
                int right = x0 < x1 ? x1 : x0;
                for (int x = left; x <= right; x++) {
                    ude_fb_fill_rect_clipped(nk->framebuffer,
                        ude_rect_make(x, y0, 1, 1),
                        ude_nk_current_clip(), col);
                }
            }
            break;
        }

        case NK_COMMAND_RECT_FILLED: {
            const struct nk_command_rect_filled *r =
                (const struct nk_command_rect_filled *)cmd;
            ude_color col = nk_color_to_ude(r->color);
            ude_rect fill = ude_rect_make((int)r->x, (int)r->y,
                                           (int)r->w, (int)r->h);
            ude_fb_fill_rect_clipped(nk->framebuffer, fill,
                                      ude_nk_current_clip(), col);
            break;
        }

        case NK_COMMAND_RECT: {
            const struct nk_command_rect *r =
                (const struct nk_command_rect *)cmd;
            ude_color col = nk_color_to_ude(r->color);
            ude_rect outline = ude_rect_make((int)r->x, (int)r->y,
                                              (int)r->w, (int)r->h);
            ude_fb_draw_outline(nk->framebuffer, outline,
                                (int)r->line_thickness, col);
            break;
        }

        case NK_COMMAND_TEXT: {
            const struct nk_command_text *t =
                (const struct nk_command_text *)cmd;
            /* Use scale 1 to match the desktop's normal text size. */
            ude_fb_draw_text(nk->framebuffer, (int)t->x, (int)t->y,
                             t->string, nk_color_to_ude(t->foreground),
                             1, ude_nk_current_clip());
            break;
        }

        case NK_COMMAND_CIRCLE_FILLED:
        case NK_COMMAND_CIRCLE:
        case NK_COMMAND_TRIANGLE:
        case NK_COMMAND_TRIANGLE_FILLED:
        case NK_COMMAND_POLYGON:
        case NK_COMMAND_POLYGON_FILLED:
        case NK_COMMAND_POLYLINE:
        case NK_COMMAND_CURVE:
        case NK_COMMAND_RECT_MULTI_COLOR:
        case NK_COMMAND_IMAGE:
        case NK_COMMAND_ARC:
        case NK_COMMAND_ARC_FILLED:
        default:
            /* Not needed for the simple overlay dialogs. */
            break;
        }
    }

    /*
     * Clear Nuklear's command list for the next frame. This must be called
     * after rendering so the next frame starts with an empty command buffer.
     */
    nk_clear(nk->ctx);
}

/* ----------------------------------------------------------------------
 * Context lifecycle
 * ---------------------------------------------------------------------- */

bool ude_nuklear_init(ude_nuklear *nk, ude_framebuffer *framebuffer,
                       void *font_memory, size_t font_memory_capacity)
{
    (void)font_memory;
    (void)font_memory_capacity;

    if (nk == NULL || framebuffer == NULL)
        return false;

    memset(nk, 0, sizeof(*nk));
    nk->framebuffer = framebuffer;
    nk->fb_width = framebuffer->width;
    nk->fb_height = framebuffer->height;

    ude_nk_user_font.userdata = nk_handle_ptr(NULL);
    ude_nk_user_font.height = (float)(ude_font_text_height(1) + 4);
    ude_nk_user_font.width = ude_nk_text_width_cb;

    nk->ctx = (nk_context *)calloc(1U, sizeof(struct nk_context));
    if (nk->ctx == NULL)
        return false;

    if (!nk_init_fixed(nk->ctx, ude_nk_pool, sizeof(ude_nk_pool), &ude_nk_user_font)) {
        free(nk->ctx);
        nk->ctx = NULL;
        return false;
    }
    nk_style_set_font(nk->ctx, &ude_nk_user_font);
    {
        struct nk_color table[NK_COLOR_COUNT];
        table[NK_COLOR_TEXT] = nk_rgba(239, 240, 241, 255);
        table[NK_COLOR_WINDOW] = nk_rgba(35, 38, 41, 255);
        table[NK_COLOR_HEADER] = nk_rgba(49, 54, 59, 255);
        table[NK_COLOR_BORDER] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_BUTTON] = nk_rgba(49, 54, 59, 255);
        table[NK_COLOR_BUTTON_HOVER] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_BUTTON_ACTIVE] = nk_rgba(41, 128, 185, 255);
        table[NK_COLOR_TOGGLE] = nk_rgba(49, 54, 59, 255);
        table[NK_COLOR_TOGGLE_HOVER] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_TOGGLE_CURSOR] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_SELECT] = nk_rgba(41, 128, 185, 255);
        table[NK_COLOR_SELECT_ACTIVE] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_SLIDER] = nk_rgba(27, 30, 32, 255);
        table[NK_COLOR_SLIDER_CURSOR] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_SLIDER_CURSOR_HOVER] = nk_rgba(93, 193, 240, 255);
        table[NK_COLOR_SLIDER_CURSOR_ACTIVE] = nk_rgba(41, 128, 185, 255);
        table[NK_COLOR_PROPERTY] = nk_rgba(27, 30, 32, 255);
        table[NK_COLOR_EDIT] = nk_rgba(27, 30, 32, 255);
        table[NK_COLOR_EDIT_CURSOR] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_COMBO] = nk_rgba(35, 38, 41, 255);
        table[NK_COLOR_CHART] = nk_rgba(35, 38, 41, 255);
        table[NK_COLOR_CHART_COLOR] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_CHART_COLOR_HIGHLIGHT] = nk_rgba(239, 240, 241, 255);
        table[NK_COLOR_SCROLLBAR] = nk_rgba(27, 30, 32, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR] = nk_rgba(77, 85, 92, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nk_rgba(41, 128, 185, 255);
        table[NK_COLOR_TAB_HEADER] = nk_rgba(49, 54, 59, 255);
        nk_style_from_table(nk->ctx, table);
        nk->ctx->style.window.rounding = 4.0f;
        nk->ctx->style.button.rounding = 4.0f;
        nk->ctx->style.edit.rounding = 4.0f;
        nk->ctx->style.window.padding = nk_vec2(8.0f, 8.0f);
        nk->ctx->style.window.spacing = nk_vec2(6.0f, 6.0f);
    }

    return true;
}

void ude_nuklear_shutdown(ude_nuklear *nk)
{
    if (nk == NULL)
        return;

    if (nk->ctx != NULL) {
        nk_free(nk->ctx);
        free(nk->ctx);
        nk->ctx = NULL;
    }
    if (nk->font_fallback != NULL) {
        free(nk->font_fallback);
        nk->font_fallback = NULL;
    }
    ude_nk_clip_state.active = false;
}

/* ----------------------------------------------------------------------
 * Input translation — route UDE events into Nuklear's input state.
 * ---------------------------------------------------------------------- */

void ude_nk_key(struct nk_context *ctx, int keycode, int down, char character);

void ude_nuklear_push_event(ude_nuklear *nk, const ude_event *event)
{
    if (nk == NULL || nk->ctx == NULL || event == NULL)
        return;

    nk_input_begin(nk->ctx);

    switch (event->type) {
    case UDE_EVENT_MOUSE_MOVE:
        nk_input_motion(nk->ctx, event->data.mouse.x, event->data.mouse.y);
        break;

    case UDE_EVENT_MOUSE_DOWN:
        nk_input_motion(nk->ctx, event->data.mouse.x, event->data.mouse.y);
        nk_input_button(nk->ctx, NK_BUTTON_LEFT,
                         event->data.mouse.x, event->data.mouse.y, 1);
        break;

    case UDE_EVENT_MOUSE_UP:
        nk_input_motion(nk->ctx, event->data.mouse.x, event->data.mouse.y);
        nk_input_button(nk->ctx, NK_BUTTON_LEFT,
                         event->data.mouse.x, event->data.mouse.y, 0);
        break;

    case UDE_EVENT_MOUSE_WHEEL:
        nk_input_scroll(nk->ctx, nk_vec2(0.0f, (float)-event->data.mouse.wheel));
        break;

    case UDE_EVENT_KEY_DOWN:
        ude_nk_key(nk->ctx, event->data.key.keycode, 1,
                   event->data.key.character);
        break;

    case UDE_EVENT_KEY_UP:
        ude_nk_key(nk->ctx, event->data.key.keycode, 0,
                   event->data.key.character);
        break;

    case UDE_EVENT_NONE:
    case UDE_EVENT_WINDOW_CLOSE:
    case UDE_EVENT_QUIT:
    default:
        break;
    }

    nk_input_end(nk->ctx);
}

void ude_nk_key(struct nk_context *ctx, int keycode, int down, char character)
{
    switch (keycode) {
    case UDE_KEY_LEFT:
        nk_input_key(ctx, NK_KEY_LEFT, (nk_bool)down);
        break;
    case UDE_KEY_RIGHT:
        nk_input_key(ctx, NK_KEY_RIGHT, (nk_bool)down);
        break;
    case UDE_KEY_UP:
        nk_input_key(ctx, NK_KEY_UP, (nk_bool)down);
        break;
    case UDE_KEY_DOWN:
        nk_input_key(ctx, NK_KEY_DOWN, (nk_bool)down);
        break;
    case UDE_KEY_ENTER:
        nk_input_key(ctx, NK_KEY_ENTER, (nk_bool)down);
        break;
    case UDE_KEY_ESCAPE:
        /* Nuklear v4.13.4 has no NK_KEY_ESCAPE; consume it here. */
        break;
    case UDE_KEY_BACKSPACE:
        nk_input_key(ctx, NK_KEY_BACKSPACE, (nk_bool)down);
        break;
    case UDE_KEY_DELETE:
        nk_input_key(ctx, NK_KEY_DEL, (nk_bool)down);
        break;
    case UDE_KEY_TAB:
        nk_input_key(ctx, NK_KEY_TAB, (nk_bool)down);
        break;

    default:
        if (character != '\0' && down) {
            nk_input_char(ctx, character);
        }
        break;
    }
}

/* ----------------------------------------------------------------------
 * Render — iterate Nuklear's command list and emit ude_fb_* calls into
 * the given region.
 * ---------------------------------------------------------------------- */

void ude_nuklear_render(ude_nuklear *nk, ude_rect region)
{
    if (nk == NULL || nk->ctx == NULL)
        return;

    ude_nk_render_commands(nk, region);
}

/* ----------------------------------------------------------------------
 * Layout helpers — thin wrappers around Nuklear immediate-mode widgets.
 *
 * Call these between ude_nuklear_push_event (for the current frame's input)
 * and ude_nuklear_render. They update Nuklear's layout state and widget
 * state; the rendering happens in ude_nuklear_render via the command list.
 */

bool ude_nuklear_begin_panel(ude_nuklear *nk, const char *title, ude_rect region)
{
    struct nk_rect nk_region;

    if (nk == NULL || nk->ctx == NULL || title == NULL)
        return false;

    nk_region.x = (float)region.x;
    nk_region.y = (float)region.y;
    nk_region.w = (float)region.width;
    nk_region.h = (float)region.height;

    if (!nk_begin(nk->ctx, title, nk_region, NK_WINDOW_BORDER | NK_WINDOW_NO_SCROLLBAR)) {
        nk_end(nk->ctx);
        return false;
    }

    nk_layout_row_dynamic(nk->ctx, 26.0f, 1);
    return true;
}

void ude_nuklear_end_panel(ude_nuklear *nk)
{
    if (nk == NULL || nk->ctx == NULL)
        return;

    nk_end(nk->ctx);
}

bool ude_nuklear_check(ude_nuklear *nk, const char *label, bool *value)
{
    nk_bool nku_value;

    if (nk == NULL || nk->ctx == NULL || label == NULL || value == NULL)
        return false;

    nku_value = *value ? 1 : 0;
    if (nk_checkbox_label(nk->ctx, label, &nku_value)) {
        *value = nku_value ? true : false;
    }
    return nku_value;
}

bool ude_nuklear_button(ude_nuklear *nk, const char *label)
{
    if (nk == NULL || nk->ctx == NULL || label == NULL)
        return false;

    return nk_button_label(nk->ctx, label);
}

void ude_nuklear_input(ude_nuklear *nk, const char *label, char *buffer,
                        size_t capacity)
{
    int len;

    (void)label;

    if (nk == NULL || nk->ctx == NULL || buffer == NULL)
        return;

    len = (int)strlen(buffer);
    if ((size_t)len >= capacity)
        len = (int)(capacity - 1);
    nk_edit_string(nk->ctx, NK_EDIT_SIMPLE, buffer, &len, (int)capacity,
                   nk_filter_default);
    if (len < 0)
        len = 0;
    if ((size_t)len >= capacity)
        len = (int)(capacity - 1);
    buffer[len] = '\0';
}

void ude_nuklear_label(ude_nuklear *nk, const char *text)
{
    if (nk == NULL || nk->ctx == NULL || text == NULL)
        return;

    nk_label(nk->ctx, text, NK_TEXT_LEFT);
}

void ude_nuklear_separator(ude_nuklear *nk)
{
    if (nk == NULL || nk->ctx == NULL)
        return;

    nk_layout_row_dynamic(nk->ctx, 4.0f, 1);
    nk_spacing(nk->ctx, 1);
    nk_layout_row_dynamic(nk->ctx, 26.0f, 1);
}
