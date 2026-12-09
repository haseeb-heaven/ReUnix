/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_V7HOST_H
#define MW_V7HOST_H

#include <stdbool.h>

#include "reunix/v7_devices.h"

/* Wire Microwindows to the V7 framebuffer and input devices.  Call before
 * creating any Microwindows window.  Returns false when /dev/fb0 is not
 * usable. */
bool mw_v7host_start(void);

/* Drain pending mouse and keyboard events into Microwindows.  The session
 * installs this as a Microwindows timer callback, so it runs inside the
 * normal message loop. */
void mw_v7host_poll_input(void);

/* Force the Nano-X cursor visible (compensating for MOUSE=NOMOUSE) and present it. */
void mw_v7host_show_cursor(void);

/* Flush the software cursor rectangle after the server has moved it. */
void mw_v7host_present_cursor(void);

/* Flush the entire session surface to /dev/fb0. */
void mw_v7host_present_all(void);

/* Query live kernel memory statistics from /dev/fb0. */
bool mw_v7host_get_mem_info(struct reunix_mem_info *out);

/* Monotonic millisecond tick counter for double-click timing. */
unsigned int mw_v7host_ticks_ms(void);
void mw_v7host_advance_ticks(unsigned int delta_ms);

#endif
