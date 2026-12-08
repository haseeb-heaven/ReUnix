/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_MW_UDE_H
#define UDE_MW_UDE_H

#include <stdbool.h>
#include <stdint.h>

#include "ude/ude_event.h"
#include "ude/ude_fb.h"

/*
 * UDE-owned adapter over the pinned Microwindows mwin toolkit.
 * UDE keeps the desktop, window manager, compositor and framebuffer;
 * Microwindows renders into a UDE-owned shadow surface and receives input
 * through this API only.
 */

bool mw_ude_attach(ude_framebuffer *framebuffer);
void mw_ude_pump(void);
bool mw_ude_take_damage(ude_rect *out_rectangle);

void mw_ude_deliver_mouse(int x, int y, int buttons, int changed, uint32_t modifiers);
void mw_ude_deliver_key(int keycode, char character, uint32_t modifiers, bool pressed);
void mw_ude_deliver_event(const ude_event *event);

bool mw_ude_window_create(const char *title, ude_rect bounds);
void mw_ude_window_destroy(void);
bool mw_ude_window_alive(void);

bool mw_ude_button(const char *label, ude_rect bounds, int identifier);
bool mw_ude_edit(const char *text, ude_rect bounds, int identifier);
bool mw_ude_list(const char *const *items, int count, ude_rect bounds, int identifier);
bool mw_ude_scrollbar(ude_rect bounds, int identifier, bool vertical);
bool mw_ude_dropdown(const char *const *items, int count, ude_rect bounds, int identifier);
bool mw_ude_dropdown_add(int identifier, const char *text);
bool mw_ude_dropdown_select(int identifier, int index);

bool mw_ude_control_set_text(int identifier, const char *text);
int mw_ude_control_get_text(int identifier, char *buffer, int capacity);
bool mw_ude_list_add(int identifier, const char *text);
bool mw_ude_client_to_screen(int *x, int *y);
bool mw_ude_control_bounds(int identifier, ude_rect *out_bounds);

void mw_ude_set_command_handler(void (*handler)(int identifier, void *context),
                                void *context);
int mw_ude_last_command(void);

#endif
