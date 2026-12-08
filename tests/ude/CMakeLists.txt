# ReUnix project code; not part of original Research Unix V7.

add_executable(ude-tests
    test_harness.c
    test_main.c
    test_compositor.c
    test_customization.c
    test_desktop.c
    test_end_to_end.c
    test_framebuffer.c
    test_mem_discovery.c
    test_multitasking.c
    test_plasma_desktop.c
    test_platform.c
    test_rtc.c
    test_shell_features.c
    test_system_experience.c
    test_terminal.c
    test_version.c
    test_windows.c
    test_wm.c
)

target_link_libraries(ude-tests PRIVATE ude_host)
target_include_directories(ude-tests PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_compile_definitions(ude-tests PRIVATE
    UDE_TEST_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}"
    REUNIX_VERSION_FILE="${CMAKE_SOURCE_DIR}/VERSION"
)

add_test(NAME reunix-version COMMAND ude-tests version)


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
add_test(NAME ude-windows COMMAND ude-tests windows)
# Microwindows host prototype (optional: source comes from the materials kit).
set(REUNIX_MICROWINDOWS_SOURCE "${CMAKE_SOURCE_DIR}/reunix-materials/third_party/microwindows")
if(EXISTS "${REUNIX_MICROWINDOWS_SOURCE}/src/include/device.h")
    find_program(REUNIX_MAKE_EXECUTABLE make)
    if(REUNIX_MAKE_EXECUTABLE)
        add_custom_target(microwindows-host
            COMMAND ${REUNIX_MAKE_EXECUTABLE} -C "${REUNIX_MICROWINDOWS_SOURCE}/src"
                    CONFIG=${REUNIX_MICROWINDOWS_SOURCE}/src/Configs/config.ude-host
            BYPRODUCTS
                "${REUNIX_MICROWINDOWS_SOURCE}/src/lib/libmwin.a"
                "${REUNIX_MICROWINDOWS_SOURCE}/src/lib/libnano-X.a"
            COMMENT "Building pinned Microwindows for the host"
            VERBATIM)

        add_executable(mw-ude-tests
            test_microwindows.c
            test_harness.c
            ${CMAKE_SOURCE_DIR}/gui/ude/mw_ude.c
        )
        add_dependencies(mw-ude-tests microwindows-host)
        target_include_directories(mw-ude-tests PRIVATE
            ${CMAKE_SOURCE_DIR}/gui/ude/include
            ${CMAKE_SOURCE_DIR}/include
            ${CMAKE_SOURCE_DIR}/system-monitor/include
            "${REUNIX_MICROWINDOWS_SOURCE}/src/include")
        target_compile_definitions(mw-ude-tests PRIVATE
            _DARWIN_C_SOURCE=1
            _POSIX_C_SOURCE=200809L)
        target_link_options(mw-ude-tests PRIVATE
            "LINKER:-force_load,${REUNIX_MICROWINDOWS_SOURCE}/src/lib/libmwin.a")
        target_link_libraries(mw-ude-tests PRIVATE
            ude_host
            "${REUNIX_MICROWINDOWS_SOURCE}/src/lib/libnano-X.a"
            "${REUNIX_MICROWINDOWS_SOURCE}/src/lib/libmwimages.a"
            z m)
        add_test(NAME ude-microwindows COMMAND mw-ude-tests
                 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    endif()
endif()
