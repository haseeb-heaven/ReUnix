/* ReUnix project code; not part of AT&T Bell Labs Unix V7. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "windows.h"

#include "test_harness.h"
#include "ude/mw_ude.h"
#include "ude/ude_fb.h"

static int last_command;

static void test_command_handler(int identifier, void *context)
{
    (void)context;
    last_command = identifier;
}

static void click_client(int x, int y)
{
    UDE_CHECK(mw_ude_client_to_screen(&x, &y));
    mw_ude_deliver_mouse(x, y, 0, 0, 0);
    mw_ude_deliver_mouse(x, y, 1, 1, 0);
    mw_ude_deliver_mouse(x, y, 0, 1, 0);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine,
                   int nCmdShow)
{
    ude_framebuffer framebuffer;
    const char *list_items[3] = {"alpha", "beta", "gamma"};
    const char *menu_items[2] = {"Open", "Quit"};
    ude_rect damage;
    char text[64];
    int exit_code;

    (void)hInstance;
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;

    {
        FILE *diag = fopen("/tmp/diag_main.log", "w");
        if (diag != NULL) {
            fprintf(diag, "WinMain start\n");
            fclose(diag);
        }
    }
    UDE_CHECK(ude_fb_create(&framebuffer, 800, 600, UDE_PIXEL_FORMAT_RGB888));
    fprintf(stderr, "MWTEST fb=%p %dx%d\n", (void *)framebuffer.pixels, framebuffer.width,
            framebuffer.height);
    UDE_CHECK(mw_ude_attach(&framebuffer));
    fprintf(stderr, "MWTEST attach\n");
    mw_ude_set_command_handler(test_command_handler, NULL);

    UDE_CHECK(mw_ude_window_create("Microwindows on ReUnix",
                                   ude_rect_make(20, 20, 640, 460)));
    fprintf(stderr, "MWTEST window=%d\n", (int)mw_ude_window_alive());
    UDE_CHECK(mw_ude_window_alive());
    UDE_CHECK(mw_ude_button("OK", ude_rect_make(20, 20, 100, 30), 101));
    UDE_CHECK(mw_ude_edit("initial", ude_rect_make(20, 60, 220, 28), 102));
    UDE_CHECK(mw_ude_list(list_items, 3, ude_rect_make(20, 100, 220, 120), 103));
    UDE_CHECK(mw_ude_scrollbar(ude_rect_make(260, 100, 16, 120), 104, true));
    UDE_CHECK(mw_ude_dropdown(menu_items, 2, ude_rect_make(300, 20, 160, 28), 105));

    mw_ude_pump();

    /* Button click. */
    last_command = 0;
    click_client(20 + 50, 20 + 15);
    mw_ude_pump();
    UDE_CHECK_EQUAL_INT(101, last_command);

    /* Focus the edit control and type a character. */
    click_client(20 + 40, 60 + 14);
    mw_ude_pump();
    mw_ude_deliver_key('Z', 'Z', 0, true);
    mw_ude_deliver_key('Z', 'Z', 0, false);
    mw_ude_pump();
    UDE_CHECK(mw_ude_control_get_text(102, text, sizeof(text)) > 0);
    UDE_CHECK(strchr(text, 'Z') != NULL);

    /* List insertion. */
    UDE_CHECK(mw_ude_list_add(103, "delta"));

    /* Dropdown selection dispatches WM_COMMAND. */
    last_command = 0;
    UDE_CHECK(mw_ude_dropdown_select(105, 1));
    mw_ude_pump();
    UDE_CHECK_EQUAL_INT(105, last_command);

    /* Damage tracking and a rendered screenshot. */
    UDE_CHECK(mw_ude_take_damage(&damage));
    UDE_CHECK(!ude_rect_is_empty(damage));
    UDE_CHECK(ude_fb_write_ppm(&framebuffer, "mw_ude_desktop.ppm"));

    /* Clean window destruction. */
    mw_ude_window_destroy();
    mw_ude_pump();
    UDE_CHECK(!mw_ude_window_alive());

    ude_fb_destroy(&framebuffer);
    exit_code = ude_test_finish("microwindows");
    exit(exit_code);
    return exit_code;
}
