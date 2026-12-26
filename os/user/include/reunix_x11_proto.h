/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Compact binary X11 wire protocol for True Unix /usr/bin/Xorg and libX11.a
 * over AF_UNIX (/usr/reunix-x11.sock).
 */
#ifndef REUNIX_X11_PROTO_H
#define REUNIX_X11_PROTO_H

#include <stdint.h>

#define TU_X11_SOCK_PATH "/usr/reunix-x11.sock"
#define TU_X11_MAGIC     0x58313130U

#define TU_X_OP_HELLO          1U
#define TU_X_OP_CREATE_WIN     2U
#define TU_X_OP_MAP_WIN        3U
#define TU_X_OP_UNMAP_WIN      4U
#define TU_X_OP_DESTROY_WIN    5U
#define TU_X_OP_SELECT_INPUT   6U
#define TU_X_OP_FILL_RECT      7U
#define TU_X_OP_DRAW_RECT      8U
#define TU_X_OP_DRAW_LINE      9U
#define TU_X_OP_DRAW_STR       10U
#define TU_X_OP_CLEAR_WIN      11U
#define TU_X_OP_SYNC           12U
#define TU_X_OP_MOVE_RESIZE    13U
#define TU_X_OP_STORE_NAME     14U

#define TU_X_PKT_REPLY         100U
#define TU_X_PKT_EVENT         101U

struct tu_x_req {
    uint32_t magic;
    uint32_t op;
    uint32_t seq;
    uint32_t win;
    uint32_t parent;
    int32_t  x;
    int32_t  y;
    uint32_t w;
    uint32_t h;
    uint32_t fg;
    uint32_t bg;
    int32_t  mask;
    uint32_t len;
    char     text[64];
};

struct tu_x_reply_or_event {
    uint32_t pkt_type;
    uint32_t seq;
    uint32_t ev_type;
    uint32_t win;
    int32_t  x;
    int32_t  y;
    uint32_t w;
    uint32_t h;
    uint32_t code;
    uint32_t state;
};

#endif
