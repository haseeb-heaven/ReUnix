/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_EVENT_H
#define UDE_EVENT_H

#include <stdbool.h>
#include <stdint.h>

#define UDE_MODIFIER_SHIFT 0x01U
#define UDE_MODIFIER_CONTROL 0x02U
#define UDE_MODIFIER_ALT 0x04U

#define UDE_MOUSE_BUTTON_LEFT 0x01U
#define UDE_MOUSE_BUTTON_MIDDLE 0x02U
#define UDE_MOUSE_BUTTON_RIGHT 0x04U

#define UDE_KEY_UP 1000
#define UDE_KEY_DOWN 1001
#define UDE_KEY_LEFT 1002
#define UDE_KEY_RIGHT 1003
#define UDE_KEY_ENTER 1004
#define UDE_KEY_ESCAPE 1005
#define UDE_KEY_BACKSPACE 1006
#define UDE_KEY_DELETE 1007
#define UDE_KEY_TAB 1008
#define UDE_KEY_HOME 1009
#define UDE_KEY_END 1010

typedef enum ude_event_type {
    UDE_EVENT_NONE = 0,
    UDE_EVENT_KEY_DOWN,
    UDE_EVENT_KEY_UP,
    UDE_EVENT_MOUSE_MOVE,
    UDE_EVENT_MOUSE_DOWN,
    UDE_EVENT_MOUSE_UP,
    UDE_EVENT_MOUSE_WHEEL,
    UDE_EVENT_WINDOW_CLOSE,
    UDE_EVENT_QUIT
} ude_event_type;

typedef struct ude_key_event {
    int keycode;
    char character;
    uint32_t modifiers;
} ude_key_event;

typedef struct ude_mouse_event {
    int32_t x;
    int32_t y;
    int32_t wheel;
    uint8_t button;
} ude_mouse_event;

typedef struct ude_event {
    ude_event_type type;
    union {
        ude_key_event key;
        ude_mouse_event mouse;
    } data;
} ude_event;

static inline ude_event ude_event_make_key(ude_event_type type, int keycode, char character,
                                            uint32_t modifiers)
{
    ude_event event;

    event.type = type;
    event.data.key.keycode = keycode;
    event.data.key.character = character;
    event.data.key.modifiers = modifiers;
    return event;
}

static inline ude_event ude_event_make_mouse(ude_event_type type, int32_t x, int32_t y,
                                              uint8_t button)
{
    ude_event event;

    event.type = type;
    event.data.mouse.x = x;
    event.data.mouse.y = y;
    event.data.mouse.wheel = 0;
    event.data.mouse.button = button;
    return event;
}

static inline ude_event ude_event_make_wheel(int32_t x, int32_t y, int32_t wheel)
{
    ude_event event;

    event.type = UDE_EVENT_MOUSE_WHEEL;
    event.data.mouse.x = x;
    event.data.mouse.y = y;
    event.data.mouse.wheel = wheel;
    event.data.mouse.button = 0U;
    return event;
}

static inline ude_event ude_event_make_simple(ude_event_type type)
{
    ude_event event;

    event.type = type;
    event.data.mouse.x = 0;
    event.data.mouse.y = 0;
    event.data.mouse.wheel = 0;
    event.data.mouse.button = 0;
    return event;
}

#endif
