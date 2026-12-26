# ReUnix project code; not part of original Research Unix V7.

add_executable(ude-tests
    test_harness.c
    test_main.c
    test_compositor.c
    test_customization.c
    test_desktop.c
    test_end_to_end.c
    test_framebuffer.c
    test_kde_style.c
    test_lock_session.c
    test_mem_discovery.c
    test_multitasking.c
    test_plasma_desktop.c
    test_platform.c
    test_rtc.c
    test_shell_features.c
    test_snake.c
    test_system_experience.c
    test_terminal.c
    test_utrash.c
    test_version.c
    test_w6_apps.c
    test_windows.c
    test_wm.c
)

target_link_libraries(ude-tests PRIVATE ude_host)
target_include_directories(ude-tests PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/os/user/libauth)
target_compile_definitions(ude-tests PRIVATE
    UDE_TEST_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}"
    REUNIX_VERSION_FILE="${CMAKE_SOURCE_DIR}/VERSION"
)

add_test(NAME reunix-version COMMAND ude-tests version)


add_test(NAME ude-kde-style COMMAND ude-tests kde-style)
add_test(NAME ude-lock-session COMMAND ude-tests lock-session)
add_test(NAME ude-end-to-end COMMAND ude-tests end-to-end)
add_test(NAME ude-framebuffer COMMAND ude-tests framebuffer)
add_test(NAME ude-mem-discovery COMMAND ude-tests mem-discovery)
add_test(NAME ude-multitasking COMMAND ude-tests multitasking)
add_test(NAME ude-plasma-desktop COMMAND ude-tests plasma-desktop)
add_test(NAME ude-window-manager COMMAND ude-tests window-manager)
add_test(NAME ude-input-queue COMMAND ude-tests input-queue)
add_test(NAME ude-compositor COMMAND ude-tests compositor)
add_test(NAME ude-customization COMMAND ude-tests customization)
add_test(NAME ude-desktop COMMAND ude-tests desktop)
add_test(NAME ude-platform-file-manager COMMAND ude-tests platform-file-manager)
add_test(NAME ude-rtc COMMAND ude-tests rtc)
add_test(NAME ude-shell-features COMMAND ude-tests shell-features)
add_test(NAME ude-system-experience COMMAND ude-tests system-experience)
add_test(NAME ude-terminal COMMAND ude-tests terminal)
add_test(NAME ude-utrash COMMAND ude-tests utrash)
add_test(NAME ude-windows COMMAND ude-tests windows)
add_test(NAME ude-snake COMMAND ude-tests snake)
add_test(NAME ude-w6-apps COMMAND ude-tests w6-apps)
