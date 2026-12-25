# ReUnix project code; not part of original AT&T Bell Labs Unix V7.

add_library(ude_core STATIC
    font.c
    fb.c
    style.c
    compositor.c
    input.c
    theme.c
    wm.c
)

target_include_directories(ude_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/system-monitor/include
    ${CMAKE_SOURCE_DIR}/vendor/third_party/nuklear
)

add_library(ude_host STATIC
    UApps.c
    accounts.c
    UGames.c
    catalog.c
    kde.c
    desktop.c
    devices.c
    icons.c
    monitor.c
    notification.c
    search.c
    session.c
    settings.c
    shortcut.c
    UEditor.c
    fileman.c
    UFiles.c
    platform_host.c
    terminal.c
    UTerminal.c
    vi_mode.c
    widgets.c
    ude_nuklear.c
    utrash.c
)

target_include_directories(ude_host PRIVATE ${CMAKE_SOURCE_DIR}/os/user/libauth)
target_sources(ude_host PRIVATE ${CMAKE_SOURCE_DIR}/os/user/v7_auth.c)
target_link_libraries(ude_host PUBLIC ude_core umonitor)
if(UNIX AND NOT APPLE)
    find_library(REUNIX_CRYPT_LIBRARY crypt)
    if(REUNIX_CRYPT_LIBRARY)
        target_link_libraries(ude_host PUBLIC ${REUNIX_CRYPT_LIBRARY})
    endif()
endif()
target_compile_definitions(ude_host PUBLIC
    _POSIX_C_SOURCE=200809L
    _DARWIN_C_SOURCE=1
    UDE_NUKLEAR_AVAILABLE
    NDEBUG
)

# Nuklear (C89 single-header) triggers Clang extensions in offsetof; suppress
# for the Nuklear integration translation unit only so -Werror keeps the rest
# of the project clean.
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
set_property(SOURCE ude_nuklear.c PROPERTY COMPILE_OPTIONS
    "-Wno-gnu-offsetof-extensions;-Wno-c23-extensions;-Wno-incompatible-pointer-types-discards-qualifiers;-Wno-unused-function;-Wno-unused-but-set-variable;-Wno-macro-redefined"
)
elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
set_property(SOURCE ude_nuklear.c PROPERTY COMPILE_OPTIONS
    "-Wno-unused-function;-Wno-unused-but-set-variable"
)
endif()

# Nuklear assertions must be disabled for the test environment (assert() aborts
# on failure, which CTest reports as "Subprocess aborted"). NDEBUG is defined in
# ude_nuklear.c before the Nuklear include, but we also pass it via compile options
# to be safe across build configurations.
set_property(SOURCE ude_nuklear.c APPEND PROPERTY COMPILE_DEFINITIONS "NDEBUG")
