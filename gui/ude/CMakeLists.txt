# ReUnix project code; not part of original Research Unix V7.

add_library(ude_core STATIC
    font.c
    fb.c
    compositor.c
    input.c
    theme.c
    wm.c
)

target_include_directories(ude_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_library(ude_host STATIC
    apps.c
    desktop.c
    editor_window.c
    fileman.c
    fileman_window.c
    platform_host.c
    terminal.c
    terminal_window.c
)

target_link_libraries(ude_host PUBLIC ude_core)
target_compile_definitions(ude_host PUBLIC
    _POSIX_C_SOURCE=200809L
    _DARWIN_C_SOURCE=1
)
