/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/mw_ude.h"

#include <string.h>

#include "windows.h"
#include "wintern.h"

#define MW_UDE_MAX_CONTROLS 256

/* Implemented by the UDE screen driver in the Microwindows tree (scr_ude.c). */
void ude_screen_set_target(void *pixels, int width, int height, int pitch, int bpp);
void ude_screen_set_update_callback(void (*callback)(void *context, int x, int y, int width,
                                                     int height), void *context);

static HWND mw_main_window;
static bool mw_window_alive;
static HWND mw_controls[MW_UDE_MAX_CONTROLS];
static int mw_last_command;
static void (*mw_command_handler)(int identifier, void *context);
static void *mw_command_context;
static bool mw_damage_valid;
static ude_rect mw_damage;

static int mw_max_int(int left, int right)
{
    return left > right ? left : right;
}

static int mw_min_int(int left, int right)
{
    return left < right ? left : right;
}

static void mw_ude_note_damage(void *context, int x, int y, int width, int height)
{
    ude_rect rectangle = ude_rect_make(x, y, width, height);

    (void)context;
    if (!mw_damage_valid) {
        mw_damage = rectangle;
        mw_damage_valid = true;
        return;
    }
    {
        int x0 = mw_min_int(mw_damage.x, rectangle.x);
        int y0 = mw_min_int(mw_damage.y, rectangle.y);
        int x1 = mw_max_int(mw_damage.x + mw_damage.width, rectangle.x + rectangle.width);
        int y1 = mw_max_int(mw_damage.y + mw_damage.height, rectangle.y + rectangle.height);
        mw_damage = ude_rect_make(x0, y0, x1 - x0, y1 - y0);
    }
}

static LRESULT CALLBACK mw_ude_window_proc(HWND window, UINT message, WPARAM wparam,
                                           LPARAM lparam)
{
    switch (message) {
    case WM_COMMAND:
        mw_last_command = (int)LOWORD(wparam);
        if (mw_command_handler != NULL)
            mw_command_handler(mw_last_command, mw_command_context);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        BeginPaint(window, &paint);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY:
        mw_window_alive = false;
        return 0;
    default:
        return DefWindowProc(window, message, wparam, lparam);
    }
}

bool mw_ude_attach(ude_framebuffer *framebuffer)
{
    if (framebuffer == NULL || framebuffer->pixels == NULL)
        return false;
    ude_screen_set_target(framebuffer->pixels, framebuffer->width, framebuffer->height,
                          framebuffer->pitch, framebuffer->bytes_per_pixel * 8);
    ude_screen_set_update_callback(mw_ude_note_damage, NULL);
    return true;
}

void mw_ude_pump(void)
{
    MSG message;

    while (PeekMessage(&message, NULL, 0, 0, PM_REMOVE) && message.message != WM_QUIT) {
        TranslateMessage(&message);
        DispatchMessage(&message);
    }
    MwSelect(FALSE);
    MwHandleTimers();
}

bool mw_ude_take_damage(ude_rect *out_rectangle)
{
    if (!mw_damage_valid)
        return false;
    if (out_rectangle != NULL)
        *out_rectangle = mw_damage;
    mw_damage_valid = false;
    return true;
}

static MWKEYMOD mw_ude_modifiers(uint32_t modifiers)
{
    MWKEYMOD result = 0;

    if ((modifiers & UDE_MODIFIER_SHIFT) != 0)
        result |= MWKMOD_LSHIFT;
    if ((modifiers & UDE_MODIFIER_CONTROL) != 0)
        result |= MWKMOD_LCTRL;
    if ((modifiers & UDE_MODIFIER_ALT) != 0)
        result |= MWKMOD_LALT;
    return result;
}

void mw_ude_deliver_mouse(int x, int y, int buttons, int changed, uint32_t modifiers)
{
    int mw_buttons = 0;
    int mw_changed = 0;

    cursorx = (MWCOORD)x;
    cursory = (MWCOORD)y;
    MwCheckMouseWindow();
    if ((buttons & 0x01) != 0)
        mw_buttons |= MWBUTTON_L;
    if ((buttons & 0x02) != 0)
        mw_buttons |= MWBUTTON_M;
    if ((buttons & 0x04) != 0)
        mw_buttons |= MWBUTTON_R;
    if ((changed & 0x01) != 0)
        mw_changed |= MWBUTTON_L;
    if ((changed & 0x02) != 0)
        mw_changed |= MWBUTTON_M;
    if ((changed & 0x04) != 0)
        mw_changed |= MWBUTTON_R;
    MwDeliverMouseEvent(mw_buttons, mw_changed, mw_ude_modifiers(modifiers));
}

static MWKEY mw_ude_key_value(int keycode, char character)
{
    switch (keycode) {
    case UDE_KEY_ENTER:
        return MWKEY_ENTER;
    case UDE_KEY_BACKSPACE:
        return MWKEY_BACKSPACE;
    case UDE_KEY_TAB:
        return MWKEY_TAB;
    case UDE_KEY_ESCAPE:
        return MWKEY_ESCAPE;
    case UDE_KEY_LEFT:
        return MWKEY_LEFT;
    case UDE_KEY_RIGHT:
        return MWKEY_RIGHT;
    case UDE_KEY_UP:
        return MWKEY_UP;
    case UDE_KEY_DOWN:
        return MWKEY_DOWN;
    case UDE_KEY_HOME:
        return MWKEY_HOME;
    case UDE_KEY_END:
        return MWKEY_END;
    case UDE_KEY_DELETE:
        return MWKEY_DELETE;
    default:
        return (MWKEY)(unsigned char)character;
    }
}

void mw_ude_deliver_key(int keycode, char character, uint32_t modifiers, bool pressed)
{
    MwDeliverKeyboardEvent(mw_ude_key_value(keycode, character), mw_ude_modifiers(modifiers), 0,
                           pressed ? TRUE : FALSE);
}

void mw_ude_deliver_event(const ude_event *event)
{
    static int buttons;
    static int wheel_accumulator;

    if (event == NULL)
        return;
    switch (event->type) {
    case UDE_EVENT_MOUSE_MOVE:
        mw_ude_deliver_mouse(event->data.mouse.x, event->data.mouse.y, buttons, 0, 0);
        break;
    case UDE_EVENT_MOUSE_DOWN:
    case UDE_EVENT_MOUSE_UP: {
        int before = buttons;
        int button = event->data.mouse.button;
        int mask = (button & UDE_MOUSE_BUTTON_LEFT) ? 0x01
                   : (button & UDE_MOUSE_BUTTON_MIDDLE) ? 0x02
                                                       : 0x04;
        if (event->type == UDE_EVENT_MOUSE_DOWN)
            buttons |= mask;
        else
            buttons &= ~mask;
        mw_ude_deliver_mouse(event->data.mouse.x, event->data.mouse.y, buttons,
                             buttons ^ before, 0);
        break;
    }
    case UDE_EVENT_MOUSE_WHEEL:
        wheel_accumulator += event->data.mouse.wheel;
        if (wheel_accumulator > 0) {
            MwDeliverMouseEvent(MWBUTTON_SCROLLUP, MWBUTTON_SCROLLUP, 0);
            wheel_accumulator = 0;
        } else if (wheel_accumulator < 0) {
            MwDeliverMouseEvent(MWBUTTON_SCROLLDN, MWBUTTON_SCROLLDN, 0);
            wheel_accumulator = 0;
        }
        break;
    case UDE_EVENT_KEY_DOWN:
        mw_ude_deliver_key(event->data.key.keycode, event->data.key.character,
                           event->data.key.modifiers, true);
        break;
    case UDE_EVENT_KEY_UP:
        mw_ude_deliver_key(event->data.key.keycode, event->data.key.character,
                           event->data.key.modifiers, false);
        break;
    default:
        break;
    }
}

bool mw_ude_window_create(const char *title, ude_rect bounds)
{
    WNDCLASS window_class;

    if (mw_main_window != NULL)
        return false;
    memset(&window_class, 0, sizeof(window_class));
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = mw_ude_window_proc;
    window_class.hInstance = rootwp->hInstance;
    window_class.hbrBackground = (HBRUSH)(COLOR_3DFACE + 1);
    window_class.lpszClassName = "ReUnixMwUde";
    window_class.hCursor = LoadCursor(0, IDC_ARROW);
    if (!RegisterClass(&window_class))
        return false;

    mw_main_window = CreateWindowEx(WS_EX_CLIENTEDGE, "ReUnixMwUde",
                                    title != NULL ? title : "Microwindows",
                                    WS_OVERLAPPEDWINDOW | WS_VISIBLE, bounds.x, bounds.y,
                                    bounds.width, bounds.height, NULL, NULL,
                                    window_class.hInstance, NULL);
    if (mw_main_window != NULL) {
        ShowWindow(mw_main_window, SW_SHOW);
        UpdateWindow(mw_main_window);
    }
    mw_window_alive = mw_main_window != NULL;
    return mw_window_alive;
}

void mw_ude_window_destroy(void)
{
    if (mw_main_window != NULL) {
        DestroyWindow(mw_main_window);
        mw_main_window = NULL;
    }
}

bool mw_ude_window_alive(void)
{
    return mw_window_alive;
}

static bool mw_ude_register_control(HWND control, int identifier)
{
    if (control == NULL || identifier < 0 || identifier >= MW_UDE_MAX_CONTROLS)
        return false;
    mw_controls[identifier] = control;
    return true;
}

bool mw_ude_button(const char *label, ude_rect bounds, int identifier)
{
    HWND control;

    if (mw_main_window == NULL)
        return false;
    control = CreateWindowEx(0, "BUTTON", label,
                             WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, bounds.x, bounds.y,
                             bounds.width, bounds.height, mw_main_window,
                             (HMENU)(intptr_t)identifier, rootwp->hInstance, NULL);
    return mw_ude_register_control(control, identifier);
}

bool mw_ude_edit(const char *text, ude_rect bounds, int identifier)
{
    HWND control;

    if (mw_main_window == NULL)
        return false;
    control = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", text,
                             WS_CHILD | WS_VISIBLE | ES_LEFT, bounds.x, bounds.y,
                             bounds.width, bounds.height, mw_main_window,
                             (HMENU)(intptr_t)identifier, rootwp->hInstance, NULL);
    return mw_ude_register_control(control, identifier);
}

bool mw_ude_list(const char *const *items, int count, ude_rect bounds, int identifier)
{
    HWND control;

    if (mw_main_window == NULL)
        return false;
    control = CreateWindowEx(WS_EX_CLIENTEDGE, "LISTBOX", "",
                             WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY, bounds.x,
                             bounds.y, bounds.width, bounds.height, mw_main_window,
                             (HMENU)(intptr_t)identifier, rootwp->hInstance, NULL);
    if (!mw_ude_register_control(control, identifier))
        return false;
    for (int index = 0; index < count; index++)
        SendMessage(control, LB_ADDSTRING, 0, (LPARAM)items[index]);
    return true;
}

bool mw_ude_scrollbar(ude_rect bounds, int identifier, bool vertical)
{
    HWND control;

    if (mw_main_window == NULL)
        return false;
    control = CreateWindowEx(0, "SCROLLBAR", "",
                             WS_CHILD | WS_VISIBLE | (vertical ? SBS_VERT : SBS_HORZ),
                             bounds.x, bounds.y, bounds.width, bounds.height, mw_main_window,
                             (HMENU)(intptr_t)identifier, rootwp->hInstance, NULL);
    return mw_ude_register_control(control, identifier);
}

bool mw_ude_dropdown(const char *const *items, int count, ude_rect bounds, int identifier)
{
    HWND control;

    if (mw_main_window == NULL)
        return false;
    control = CreateWindowEx(0, "COMBOBOX", "",
                             WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST,
                             bounds.x, bounds.y, bounds.width, bounds.height, mw_main_window,
                             (HMENU)(intptr_t)identifier, rootwp->hInstance, NULL);
    if (!mw_ude_register_control(control, identifier))
        return false;
    for (int index = 0; index < count; index++)
        SendMessage(control, CB_ADDSTRING, 0, (LPARAM)items[index]);
    return true;
}

bool mw_ude_dropdown_add(int identifier, const char *text)
{
    if (identifier < 0 || identifier >= MW_UDE_MAX_CONTROLS ||
        mw_controls[identifier] == NULL)
        return false;
    return SendMessage(mw_controls[identifier], CB_ADDSTRING, 0, (LPARAM)text) >= 0;
}

bool mw_ude_dropdown_select(int identifier, int index)
{
    HWND control;

    if (identifier < 0 || identifier >= MW_UDE_MAX_CONTROLS)
        return false;
    control = mw_controls[identifier];
    if (control == NULL)
        return false;
    if (SendMessage(control, CB_SETCURSEL, (WPARAM)index, 0) == CB_ERR)
        return false;
    SendMessage(mw_main_window, WM_COMMAND,
                MAKEWPARAM(identifier, CBN_SELCHANGE), (LPARAM)control);
    return true;
}

bool mw_ude_control_set_text(int identifier, const char *text)
{
    if (identifier < 0 || identifier >= MW_UDE_MAX_CONTROLS ||
        mw_controls[identifier] == NULL)
        return false;
    return SetWindowText(mw_controls[identifier], text) != 0;
}

int mw_ude_control_get_text(int identifier, char *buffer, int capacity)
{
    if (identifier < 0 || identifier >= MW_UDE_MAX_CONTROLS ||
        mw_controls[identifier] == NULL || buffer == NULL || capacity <= 0)
        return 0;
    return GetWindowText(mw_controls[identifier], buffer, capacity);
}

bool mw_ude_list_add(int identifier, const char *text)
{
    if (identifier < 0 || identifier >= MW_UDE_MAX_CONTROLS ||
        mw_controls[identifier] == NULL)
        return false;
    return SendMessage(mw_controls[identifier], LB_ADDSTRING, 0, (LPARAM)text) >= 0;
}

bool mw_ude_client_to_screen(int *x, int *y)
{
    POINT point;

    if (mw_main_window == NULL || x == NULL || y == NULL)
        return false;
    point.x = *x;
    point.y = *y;
    if (!ClientToScreen(mw_main_window, &point))
        return false;
    *x = point.x;
    *y = point.y;
    return true;
}

bool mw_ude_control_bounds(int identifier, ude_rect *out_bounds)
{
    RECT rectangle;

    if (identifier < 0 || identifier >= MW_UDE_MAX_CONTROLS ||
        mw_controls[identifier] == NULL || out_bounds == NULL)
        return false;
    if (!GetWindowRect(mw_controls[identifier], &rectangle))
        return false;
    out_bounds->x = rectangle.left;
    out_bounds->y = rectangle.top;
    out_bounds->width = rectangle.right - rectangle.left;
    out_bounds->height = rectangle.bottom - rectangle.top;
    return true;
}

void mw_ude_set_command_handler(void (*handler)(int identifier, void *context),
                                void *context)
{
    mw_command_handler = handler;
    mw_command_context = context;
}

int mw_ude_last_command(void)
{
    return mw_last_command;
}
