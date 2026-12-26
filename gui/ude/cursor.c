/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_cursor.h"

#include <stddef.h>

/* 'X' = dark outline, 'W' = light body, '.' = transparent. */
static const char *const cursor_arrow[UDE_CURSOR_HEIGHT] = {
    "X...........",
    "XX..........",
    "XWX.........",
    "XWWX........",
    "XWWWX.......",
    "XWWWWX......",
    "XWWWWWX.....",
    "XWWWWWWX....",
    "XWWWWWWWX...",
    "XWWWWWXXXX..",
    "XWWXWWX.....",
    "XWX.XWWX....",
    "XX...XWWX...",
    "X.....XX....",
    "............",
    "............",
};

static const char *const cursor_hand[UDE_CURSOR_HEIGHT] = {
    "....XX......",
    "...XWWX.....",
    "...XWWX.....",
    "...XWWX.....",
    "...XWWXXX...",
    "...XWWXWWXX.",
    "XXXWWXWWXWX.",
    "XWWWWWWXWWX.",
    "XWWWWWWWWWWX",
    "XWWWWWWWWWWX",
    ".XWWWWWWWWX.",
    "..XWWWWWWX..",
    "...XXXXXX...",
    "............",
    "............",
    "............",
};

static const char *const cursor_text[UDE_CURSOR_HEIGHT] = {
    "....XXXX....",
    "....X..X....",
    "........X...",
    "........X...",
    ".......X....",
    ".......X....",
    "......X.....",
    "......X.....",
    ".....X......",
    ".....X......",
    "....X.......",
    "....X.......",
    "...X........",
    "...X........",
    "....XXXX....",
    "............",
};

static const char *const cursor_move[UDE_CURSOR_HEIGHT] = {
    ".....XX.....",
    "....XWWX....",
    "...XWWWWX...",
    ".....XX.....",
    ".....XX.....",
    ".....XX.....",
    "..X..XX..X..",
    ".XWWXXXXWWX.",
    ".XWWXXXXWWX.",
    "..X..XX..X..",
    ".....XX.....",
    ".....XX.....",
    ".....XX.....",
    "...XWWWWX...",
    "....XWWX....",
    ".....XX.....",
};

static const char *const cursor_resize_h[UDE_CURSOR_HEIGHT] = {
    "............",
    "............",
    "............",
    "............",
    ".....XX.....",
    "....XWWX....",
    "X..XWWWWX..X",
    "XWWWWWWWWWWX",
    "XWWWWWWWWWWX",
    "X..XWWWWX..X",
    "....XWWX....",
    ".....XX.....",
    "............",
    "............",
    "............",
    "............",
};

static const char *const cursor_resize_v[UDE_CURSOR_HEIGHT] = {
    ".....XX.....",
    "....XWWX....",
    "...XWWWWX...",
    "..XXWWWWXX..",
    "...XWWWWX...",
    ".....XX.....",
    ".....XX.....",
    ".....XX.....",
    ".....XX.....",
    ".....XX.....",
    ".....XX.....",
    "...XWWWWX...",
    "..XXWWWWXX..",
    "...XWWWWX...",
    "....XWWX....",
    ".....XX.....",
};

static const char *const cursor_crosshair[UDE_CURSOR_HEIGHT] = {
    "............",
    "............",
    "............",
    ".....X......",
    ".....X......",
    ".....X......",
    ".....X......",
    "XXXXXXXXX...",
    ".....X......",
    ".....X......",
    ".....X......",
    ".....X......",
    "............",
    "............",
    "............",
    "............",
};

const char *const *ude_cursor_bitmap(ude_cursor_shape shape)
{
    switch (shape) {
    case UDE_CURSOR_HAND:
        return cursor_hand;
    case UDE_CURSOR_TEXT:
        return cursor_text;
    case UDE_CURSOR_MOVE:
        return cursor_move;
    case UDE_CURSOR_RESIZE_HORIZONTAL:
        return cursor_resize_h;
    case UDE_CURSOR_RESIZE_VERTICAL:
        return cursor_resize_v;
    case UDE_CURSOR_CROSSHAIR:
        return cursor_crosshair;
    case UDE_CURSOR_ARROW:
    default:
        return cursor_arrow;
    }
}

void ude_cursor_hotspot(ude_cursor_shape shape, int *hot_x, int *hot_y)
{
    int x = 0;
    int y = 0;

    switch (shape) {
    case UDE_CURSOR_HAND:
        x = 5;
        y = 0;
        break;
    case UDE_CURSOR_TEXT:
        x = 7;
        y = 7;
        break;
    case UDE_CURSOR_MOVE:
    case UDE_CURSOR_RESIZE_HORIZONTAL:
    case UDE_CURSOR_RESIZE_VERTICAL:
    case UDE_CURSOR_CROSSHAIR:
        x = 6;
        y = 7;
        break;
    case UDE_CURSOR_ARROW:
    default:
        x = 0;
        y = 0;
        break;
    }

    if (hot_x != NULL) {
        *hot_x = x;
    }
    if (hot_y != NULL) {
        *hot_y = y;
    }
}

const char *ude_cursor_shape_name(ude_cursor_shape shape)
{
    switch (shape) {
    case UDE_CURSOR_HAND:
        return "hand";
    case UDE_CURSOR_TEXT:
        return "text";
    case UDE_CURSOR_MOVE:
        return "move";
    case UDE_CURSOR_RESIZE_HORIZONTAL:
        return "resize-h";
    case UDE_CURSOR_RESIZE_VERTICAL:
        return "resize-v";
    case UDE_CURSOR_CROSSHAIR:
        return "crosshair";
    case UDE_CURSOR_ARROW:
    default:
        return "arrow";
    }
}
