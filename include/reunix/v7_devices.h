/* ReUnix project code; not part of original Research Unix V7.
 * Shared kernel/userland device ABI for /dev/fb0, /dev/mouse, and /dev/kbd. */

#ifndef REUNIX_V7_DEVICES_H
#define REUNIX_V7_DEVICES_H

#ifdef REUNIX_KERNEL
typedef unsigned int reunix_u32;
typedef int reunix_i32;
typedef unsigned short reunix_u16;
typedef short reunix_i16;
typedef unsigned char reunix_u8;
typedef signed char reunix_i8;
#else
#include <stdint.h>
typedef uint32_t reunix_u32;
typedef int32_t reunix_i32;
typedef uint16_t reunix_u16;
typedef int16_t reunix_i16;
typedef uint8_t reunix_u8;
typedef int8_t reunix_i8;
#endif

#define REUNIX_FB_IOCTL_GET_INFO 0x5201
#define REUNIX_FB_IOCTL_BLIT_RECT 0x5202
#define REUNIX_FB_IOCTL_GET_MEM_INFO 0x5203
#define REUNIX_FB_IOCTL_GET_TIME_INFO 0x5204
#define REUNIX_FB_IOCTL_WAIT_TICK 0x5205

#define REUNIX_KBD_MOD_SHIFT 0x01U
#define REUNIX_KBD_MOD_CTRL 0x02U

struct reunix_fb_info {
    reunix_u32 width;
    reunix_u32 height;
    reunix_u32 pitch;
    reunix_u32 bpp;
    reunix_u32 phys_addr;
};

struct reunix_fb_blit {
    reunix_i32 x;
    reunix_i32 y;
    reunix_u32 width;
    reunix_u32 height;
    reunix_u32 src_stride_pixels;
    const reunix_u32 *pixels;
};

struct reunix_mouse_event {
    reunix_i16 delta_x;
    reunix_i16 delta_y;
    reunix_u8 buttons;
    reunix_i8 wheel;
};

struct reunix_kbd_event {
    reunix_u8 scancode;
    reunix_u8 ascii;
    reunix_u8 pressed;
    reunix_u8 modifiers;
};

struct reunix_mem_info {
    reunix_u32 page_size;
    reunix_u32 detected_pages;
    reunix_u32 usable_pages;
    reunix_u32 free_pages;
    reunix_u32 used_pages;
    reunix_u32 reserved_pages;
};

struct reunix_time_info {
    reunix_u32 utc_epoch;
    reunix_u32 rtc_valid;
};

#endif
