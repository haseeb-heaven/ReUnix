/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

#include "ude/ude_platform.h"
#include "ude/ude_terminal.h"

#include "test_harness.h"

static bool terminal_screen_contains(ude_terminal *terminal, const char *needle)
{
    for (int line_index = 0; line_index < terminal->line_count; line_index++) {
        if (strstr(ude_terminal_line_at(terminal, line_index), needle) != NULL)
            return true;
    }

    return false;
}

static void pump_until_exit(ude_terminal *terminal, int maximum_attempts)
{
    for (int attempt = 0; attempt < maximum_attempts; attempt++) {
        ude_terminal_pump(terminal);
        if (!terminal->process_started)
            return;
        ude_platform_sleep_milliseconds(20);
    }
}

static void test_terminal_byte_parsing(void)
{
    ude_terminal terminal;

    memset(&terminal, 0, sizeof(terminal));
    terminal.process.input_descriptor = -1;
    terminal.process.output_descriptor = -1;
    ude_terminal_clear(&terminal);
    ude_terminal_write(&terminal, "hello\r\nworld\b\bX\tend\n", 20);
    UDE_CHECK(strcmp(ude_terminal_line_at(&terminal, 0), "hello") == 0);
    UDE_CHECK(strcmp(ude_terminal_line_at(&terminal, 1), "worX    end") == 0);

    ude_terminal_write(&terminal, "\033[31mred\033[0m\n", 13);
    UDE_CHECK(terminal_screen_contains(&terminal, "red"));

    ude_terminal_write(&terminal, "line one\ntwo\nthree\nfour\n", 24);
    UDE_CHECK(strcmp(ude_terminal_visible_line(&terminal, UDE_TERMINAL_ROWS - 2), "four") == 0);
    UDE_CHECK(strcmp(ude_terminal_visible_line(&terminal, UDE_TERMINAL_ROWS - 1), "") == 0);
    UDE_CHECK(strcmp(ude_terminal_visible_line(&terminal, 0), "") == 0);
    UDE_CHECK(strcmp(ude_terminal_visible_line(&terminal, -1), "") == 0);
    UDE_CHECK(strcmp(ude_terminal_visible_line(&terminal, UDE_TERMINAL_ROWS), "") == 0);

    ude_terminal_clear(&terminal);
    UDE_CHECK_EQUAL_INT(1, terminal.line_count);
    UDE_CHECK(strcmp(ude_terminal_line_at(&terminal, 0), "") == 0);
}

static void test_terminal_shell_round_trip(void)
{
    ude_terminal terminal;

    UDE_CHECK(ude_terminal_initialize(&terminal, UDE_TEST_OUTPUT_DIR));
    if (!terminal.process_started) {
        fprintf(stderr, "terminal shell unavailable: %s\n", terminal.status);
        return;
    }

    ude_terminal_send_text(&terminal, "echo terminal-round-trip-42\n");
    ude_terminal_send_text(&terminal, "exit\n");
    pump_until_exit(&terminal, 300);
    UDE_CHECK(!terminal.process_started);
    UDE_CHECK(terminal_screen_contains(&terminal, "terminal-round-trip-42"));

    if (terminal.process_started)
        ude_terminal_stop(&terminal);
}

static void test_terminal_keyboard_input(void)
{
    ude_terminal terminal;
    const char *command = "echo keyboard-ok-17";

    UDE_CHECK(ude_terminal_initialize(&terminal, UDE_TEST_OUTPUT_DIR));
    if (!terminal.process_started) {
        fprintf(stderr, "terminal shell unavailable: %s\n", terminal.status);
        return;
    }

    for (size_t index = 0; index < strlen(command); index++)
        ude_terminal_handle_key(&terminal, command[index]);
    ude_terminal_handle_key(&terminal, '\r');
    ude_terminal_send_text(&terminal, "exit\n");
    pump_until_exit(&terminal, 300);
    UDE_CHECK(terminal_screen_contains(&terminal, "keyboard-ok-17"));

    if (terminal.process_started)
        ude_terminal_stop(&terminal);
}

static void test_terminal_error_paths(void)
{
    ude_terminal terminal;

    memset(&terminal, 0, sizeof(terminal));
    terminal.process.input_descriptor = -1;
    terminal.process.output_descriptor = -1;
    UDE_CHECK(!ude_terminal_initialize(NULL, UDE_TEST_OUTPUT_DIR));
    UDE_CHECK(!ude_terminal_start_shell(NULL, UDE_TEST_OUTPUT_DIR));
    UDE_CHECK_EQUAL_INT(0, terminal.line_count);

    UDE_CHECK(ude_terminal_initialize(&terminal, "/definitely/not/a/directory"));
    if (terminal.process_started) {
        UDE_CHECK(!ude_terminal_start_shell(&terminal, UDE_TEST_OUTPUT_DIR));
        ude_terminal_stop(&terminal);
    }
    UDE_CHECK(!ude_terminal_process_alive(&terminal));
    UDE_CHECK_EQUAL_INT(-1, ude_terminal_pump(&terminal));
    ude_terminal_write(NULL, "text", 4);
    ude_terminal_clear(NULL);
    UDE_CHECK(strcmp(ude_terminal_line_at(NULL, 0), "") == 0);
}

void ude_test_terminal(void)
{
    test_terminal_byte_parsing();
    test_terminal_shell_round_trip();
    test_terminal_keyboard_input();
    test_terminal_error_paths();
}
