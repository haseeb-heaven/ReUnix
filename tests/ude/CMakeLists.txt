# ReUnix project code; not part of original Research Unix V7.

add_executable(ude-tests
    test_harness.c
    test_main.c
    test_framebuffer.c
)

target_link_libraries(ude-tests PRIVATE ude_core)
target_compile_definitions(ude-tests PRIVATE
    UDE_TEST_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}"
)

add_test(NAME ude-framebuffer COMMAND ude-tests framebuffer)
