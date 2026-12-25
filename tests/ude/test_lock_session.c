/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */
/* Lock screen, input blocking, platform authentication, auto-lock and logout. */

#include <stdio.h>
#include <string.h>

#if defined(__linux__)
#include <crypt.h>
#else
extern char *crypt(const char *key, const char *salt);
#endif

#include <v7_auth.h>

#include "test_harness.h"
#include "ude/UApps.h"
#include "ude/UEditor.h"
#include "ude/UFiles.h"
#include "ude/UTerminal.h"
#include "ude/ude_desktop.h"
#include "ude/ude_fb.h"
#include "ude/ude_platform.h"

static void type_text(ude_desktop *desktop, const char *text)
{
    for (int index = 0; text[index] != '\0'; index++) {
        ude_event event = ude_event_make_key(UDE_EVENT_KEY_DOWN, text[index], text[index], 0);
        UDE_CHECK(ude_desktop_handle_event(desktop, &event));
    }
}

static void press_key(ude_desktop *desktop, int keycode, char character)
{
    ude_event event = ude_event_make_key(UDE_EVENT_KEY_DOWN, keycode, character, 0);
    UDE_CHECK(ude_desktop_handle_event(desktop, &event));
}

static void make_des_hash(const char *password, char *out, size_t capacity)
{
#if defined(__linux__)
    struct crypt_data data;
    const char *generated;

    memset(&data, 0, sizeof(data));
    generated = crypt_r(password, "ab", &data);
#else
    const char *generated = crypt(password, "ab");
#endif
    if (generated != NULL) {
        snprintf(out, capacity, "%s", generated);
    }
}

static void test_platform_authentication(void)
{
    char hash[160];

    ude_test_reset_accounts();
    UDE_CHECK(ude_test_add_account("root", "rootpw", 1));
    UDE_CHECK(ude_test_add_account("alice", "alicepw", 0));

    UDE_CHECK(ude_platform_authenticate("root", "rootpw"));
    UDE_CHECK(ude_platform_authenticate("alice", "alicepw"));
    UDE_CHECK(!ude_platform_authenticate("root", "wrong"));
    UDE_CHECK(!ude_platform_authenticate("alice", "rootpw"));
    UDE_CHECK(!ude_platform_authenticate("nobody", "alicepw"));
    UDE_CHECK(!ude_platform_authenticate(NULL, "alicepw"));
    UDE_CHECK(!ude_platform_authenticate("alice", NULL));

    /* Locked shadow entries never authenticate, even with the old password. */
    UDE_CHECK(reunix_set_shadow_hash("alice", "!locked") == 0);
    UDE_CHECK(!ude_platform_authenticate("alice", "alicepw"));
    UDE_CHECK(ude_platform_set_password("alice", "newpw"));
    UDE_CHECK(!ude_platform_authenticate("alice", "alicepw"));
    UDE_CHECK(ude_platform_authenticate("alice", "newpw"));

    /* The stored password is a salted hash, never the plaintext password. */
    UDE_CHECK(reunix_get_shadow_hash("alice", hash, sizeof(hash)) == 1);
    UDE_CHECK(strncmp(hash, "$r1$", 4) == 0);
    UDE_CHECK(strstr(hash, "newpw") == NULL);

    /* Classic crypt(3) hashes are verified with crypt(3) on host builds. */
    {
        char crypt_hash[64] = {0};

        make_des_hash("cryptpw", crypt_hash, sizeof(crypt_hash));
        UDE_CHECK(strlen(crypt_hash) == 13);
        if (strlen(crypt_hash) == 13) {
            UDE_CHECK(reunix_verify_crypt_password("cryptpw", crypt_hash));
            UDE_CHECK(!reunix_verify_crypt_password("wrongpw", crypt_hash));
            UDE_CHECK(!reunix_verify_crypt_password("cryptpw", "!locked"));
        }
    }

    /* Account listing reflects passwd and marks UID 0 as admin. */
    {
        ude_account_entry entries[UDE_PLATFORM_MAX_ACCOUNTS];
        int count = ude_platform_list_accounts(entries, UDE_PLATFORM_MAX_ACCOUNTS);
        int saw_root = 0;
        int saw_alice = 0;

        UDE_CHECK(count >= 2);
        for (int index = 0; index < count; index++) {
            if (strcmp(entries[index].username, "root") == 0) {
                UDE_CHECK(entries[index].is_admin);
                saw_root = 1;
            }
            if (strcmp(entries[index].username, "alice") == 0) {
                UDE_CHECK(!entries[index].is_admin);
                saw_alice = 1;
            }
        }
        UDE_CHECK(saw_root);
        UDE_CHECK(saw_alice);
    }
}

static void test_lock_input_and_auth(void)
{
    ude_framebuffer framebuffer;
    ude_desktop desktop;
    const ude_window *terminal;
    ude_event event;
    int height;

    ude_test_reset_accounts();
    UDE_CHECK(ude_test_add_account("root", "secret", 1));
    UDE_CHECK(ude_fb_create(&framebuffer, 1024, 768, UDE_PIXEL_FORMAT_RGB888));
    ude_desktop_init(&desktop, &framebuffer, ".");
    height = framebuffer.height;

    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_LAUNCH_TERMINAL));
    terminal = ude_wm_window_by_title(&desktop.window_manager, "Unix - Terminal");
    UDE_CHECK(terminal != NULL);
    UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&desktop.window_manager));

    /* Lock keeps the running session and its windows. */
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_LOCK_SESSION));
    UDE_CHECK(desktop.lock_active);
    UDE_CHECK(desktop.session.locked);
    UDE_CHECK(strcmp(desktop.session.locked_user, "root") == 0);
    UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&desktop.window_manager));
    UDE_CHECK(ude_wm_window_by_title(&desktop.window_manager, "Unix - Terminal") == terminal);

    /* All input is consumed by the lock screen: shortcuts and clicks stay blocked. */
    {
        ude_event shortcut = ude_event_make_key(UDE_EVENT_KEY_DOWN, 't', 't',
                                                UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT);
        ude_rect terminal_area = ude_wm_window_content_area(terminal);

        UDE_CHECK(ude_desktop_handle_event(&desktop, &shortcut));
        UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&desktop.window_manager));

        event = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, 26, height - 24,
                                     UDE_MOUSE_BUTTON_LEFT);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
        UDE_CHECK(!desktop.start_menu_open);
        event = ude_event_make_mouse(UDE_EVENT_MOUSE_MOVE, 26, height - 24, 0);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
        event = ude_event_make_mouse(UDE_EVENT_MOUSE_UP, 26, height - 24, UDE_MOUSE_BUTTON_LEFT);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
        UDE_CHECK(!desktop.start_menu_open);

        event = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, terminal_area.x + 20,
                                     terminal_area.y + 20, UDE_MOUSE_BUTTON_LEFT);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
        event = ude_event_make_mouse(UDE_EVENT_MOUSE_UP, terminal_area.x + 20,
                                     terminal_area.y + 20, UDE_MOUSE_BUTTON_LEFT);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
        UDE_CHECK(desktop.lock_active);
    }

    /* Escape cannot dismiss the lock screen and arbitrary typing does not leak out. */
    press_key(&desktop, UDE_KEY_ESCAPE, ' ');
    UDE_CHECK(desktop.lock_active);
    type_text(&desktop, "ls");
    UDE_CHECK(desktop.lock_active);
    UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&desktop.window_manager));

    /* Wrong password keeps the session locked and reports an error. */
    type_text(&desktop, "wrong");
    press_key(&desktop, UDE_KEY_ENTER, '\r');
    UDE_CHECK(desktop.lock_active);
    UDE_CHECK(desktop.session.locked);
    UDE_CHECK(desktop.lock_error[0] != '\0');
    UDE_CHECK(desktop.lock_password[0] == '\0');
    UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&desktop.window_manager));

    /* Unlock button with the wrong password also fails. */
    {
        ude_rect card = ude_rect_make((framebuffer.width - 340) / 2,
                                      (framebuffer.height - 220) / 2, 340, 220);
        int unlock_x = card.x + (card.width - 160) / 2 + 80;
        int unlock_y = card.y + 132 + 16;

        type_text(&desktop, "bad");
        event = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, unlock_x, unlock_y,
                                     UDE_MOUSE_BUTTON_LEFT);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
        UDE_CHECK(desktop.lock_active);
        UDE_CHECK(desktop.lock_error[0] != '\0');
    }

    /* Correct passwd/shadow password unlocks the preserved session. */
    type_text(&desktop, "secret");
    press_key(&desktop, UDE_KEY_ENTER, '\r');
    UDE_CHECK(!desktop.lock_active);
    UDE_CHECK(!desktop.session.locked);
    UDE_CHECK(desktop.lock_error[0] == '\0');
    UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&desktop.window_manager));
    UDE_CHECK(ude_wm_window_by_title(&desktop.window_manager, "Unix - Terminal") == terminal);

    /* The global lock shortcut works even while a terminal window is focused. */
    {
        ude_event shortcut = ude_event_make_key(UDE_EVENT_KEY_DOWN, 'l', 'l',
                                                UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &shortcut));
        UDE_CHECK(desktop.lock_active);
        type_text(&desktop, "secret");
        press_key(&desktop, UDE_KEY_ENTER, '\r');
        UDE_CHECK(!desktop.lock_active);
    }

    /* Input reaches the desktop again after successful authentication. */
    event = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, 26, height - 24,
                                 UDE_MOUSE_BUTTON_LEFT);
    UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
    UDE_CHECK(desktop.start_menu_open);

    ude_apps_reset();
    ude_editor_window_reset();
    ude_terminal_window_reset();
    ude_fileman_window_reset();
    ude_fb_destroy(&framebuffer);
}

static void test_auto_lock_timeout(void)
{
    ude_framebuffer framebuffer;
    ude_desktop desktop;
    uint64_t now;

    ude_test_reset_accounts();
    UDE_CHECK(ude_test_add_account("root", "secret", 1));
    UDE_CHECK(ude_fb_create(&framebuffer, 1024, 768, UDE_PIXEL_FORMAT_RGB888));
    ude_desktop_init(&desktop, &framebuffer, ".");

    /* Auto-lock disabled: long idle does not lock. */
    desktop.auto_lock_minutes = 0;
    desktop.last_activity_ms = ude_platform_ticks_milliseconds() - 24U * 3600U * 1000U;
    ude_desktop_tick(&desktop);
    UDE_CHECK(!desktop.lock_active);

    /* Auto-lock enabled: idle beyond the configured timeout locks the session. */
    desktop.auto_lock_minutes = 5;
    now = ude_platform_ticks_milliseconds();
    desktop.last_activity_ms = now > 6U * 60U * 1000U ? now - 6U * 60U * 1000U : 0;
    ude_desktop_tick(&desktop);
    UDE_CHECK(desktop.lock_active);
    UDE_CHECK(desktop.session.locked);
    UDE_CHECK(strcmp(desktop.session.locked_user, "root") == 0);

    /* Activity resets the idle clock. */
    type_text(&desktop, "secret");
    press_key(&desktop, UDE_KEY_ENTER, '\r');
    UDE_CHECK(!desktop.lock_active);
    desktop.auto_lock_minutes = 1;
    desktop.last_activity_ms = ude_platform_ticks_milliseconds();
    ude_desktop_tick(&desktop);
    UDE_CHECK(!desktop.lock_active);
    desktop.last_activity_ms = now > 65U * 1000U ? desktop.last_activity_ms - 65U * 1000U : 0;
    ude_desktop_tick(&desktop);
    UDE_CHECK(desktop.lock_active);

    ude_apps_reset();
    ude_editor_window_reset();
    ude_terminal_window_reset();
    ude_fileman_window_reset();
    ude_fb_destroy(&framebuffer);
}

static void test_logout(void)
{
    ude_framebuffer framebuffer;
    ude_desktop desktop;

    ude_test_reset_accounts();
    UDE_CHECK(ude_test_add_account("root", "secret", 1));
    UDE_CHECK(ude_fb_create(&framebuffer, 1024, 768, UDE_PIXEL_FORMAT_RGB888));
    ude_desktop_init(&desktop, &framebuffer, ".");

    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_LAUNCH_TERMINAL));
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_LAUNCH_FILE_MANAGER));
    UDE_CHECK_EQUAL_INT(2, ude_wm_visible_window_count(&desktop.window_manager));

    /* Logout closes the windows and ends the desktop session. */
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_SIGN_OUT));
    UDE_CHECK(desktop.logout_requested);
    UDE_CHECK(desktop.exit_requested);
    UDE_CHECK(!desktop.lock_active);
    UDE_CHECK(!desktop.login_active);
    UDE_CHECK(!desktop.session.locked);
    UDE_CHECK_EQUAL_INT(0, ude_wm_visible_window_count(&desktop.window_manager));

    ude_apps_reset();
    ude_editor_window_reset();
    ude_terminal_window_reset();
    ude_fileman_window_reset();
    ude_fb_destroy(&framebuffer);
}

void ude_test_lock_session(void)
{
    test_platform_authentication();
    test_lock_input_and_auth();
    test_auto_lock_timeout();
    test_logout();
}
