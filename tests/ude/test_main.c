/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

#include "test_harness.h"

void ude_test_compositor(void);
void ude_test_customization(void);
void ude_test_desktop(void);
void ude_test_end_to_end(void);
void ude_test_framebuffer(void);
void ude_test_kde_style(void);
void ude_test_lock_session(void);
void ude_test_mem_discovery(void);
void ude_test_multitasking(void);
void ude_test_plasma_desktop(void);
void ude_test_platform_and_file_manager(void);
void ude_test_rtc(void);
void ude_test_shell_features(void);
void ude_test_snake(void);
void ude_test_system_experience(void);
void ude_test_terminal(void);
void ude_test_utrash(void);
void ude_test_version(void);
void ude_test_windows(void);
void ude_test_window_manager(void);
void ude_test_input_queue(void);
void ude_test_w6_apps(void);

typedef struct ude_test_entry {
    const char *name;
    void (*run)(void);
} ude_test_entry;

static const ude_test_entry test_entries[] = {
    {"compositor", ude_test_compositor},
    {"customization", ude_test_customization},
    {"desktop", ude_test_desktop},
    {"end-to-end", ude_test_end_to_end},
    {"framebuffer", ude_test_framebuffer},
    {"kde-style", ude_test_kde_style},
    {"lock-session", ude_test_lock_session},
    {"mem-discovery", ude_test_mem_discovery},
    {"multitasking", ude_test_multitasking},
    {"plasma-desktop", ude_test_plasma_desktop},
    {"platform-file-manager", ude_test_platform_and_file_manager},
    {"rtc", ude_test_rtc},
    {"shell-features", ude_test_shell_features},
    {"snake", ude_test_snake},
    {"system-experience", ude_test_system_experience},
    {"terminal", ude_test_terminal},
    {"utrash", ude_test_utrash},
    {"version", ude_test_version},
    {"windows", ude_test_windows},
    {"window-manager", ude_test_window_manager},
    {"input-queue", ude_test_input_queue},
    {"w6-apps", ude_test_w6_apps},
};

int main(int argc, char **argv)
{
    const char *requested_suite = argc > 1 ? argv[1] : "all";
    int executed_count = 0;

    for (size_t index = 0; index < sizeof(test_entries) / sizeof(test_entries[0]); index++) {
        if (strcmp(requested_suite, "all") != 0 &&
            strcmp(requested_suite, test_entries[index].name) != 0)
            continue;

        test_entries[index].run();
        executed_count++;
    }

    if (executed_count == 0) {
        fprintf(stderr, "unknown test suite: %s\n", requested_suite);
        return 2;
    }

    return ude_test_finish(requested_suite);
}
