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
