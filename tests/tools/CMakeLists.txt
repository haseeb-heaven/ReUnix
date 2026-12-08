# ReUnix project code; not part of original Research Unix V7.

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/output")

add_executable(elf2aout-tests
    test_elf2aout.c
    ../common/test_harness.c
)
target_include_directories(elf2aout-tests PRIVATE ../common)
target_compile_definitions(elf2aout-tests PRIVATE
    REUNIX_ELF2AOUT_BIN="$<TARGET_FILE:elf2aout>"
    REUNIX_TEST_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}/output"
)
add_test(NAME tool-elf2aout COMMAND elf2aout-tests)

add_executable(v7fs-tool-tests
    test_v7fs_tool.c
    ../common/test_harness.c
)
target_include_directories(v7fs-tool-tests PRIVATE ../common)
target_compile_definitions(v7fs-tool-tests PRIVATE
    REUNIX_V7FS_TOOL_BIN="$<TARGET_FILE:v7fs_tool>"
    REUNIX_TEST_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}/output"
)
add_test(NAME tool-v7fs COMMAND v7fs-tool-tests)
