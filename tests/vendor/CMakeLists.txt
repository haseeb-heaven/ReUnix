# ReUnix project code; not part of original Research Unix V7.

add_executable(vendor-tests
    test_v7_sources.c
    ../ude/test_harness.c
)

target_include_directories(vendor-tests PRIVATE ../ude)
target_compile_definitions(vendor-tests PRIVATE
    REUNIX_SOURCE_ROOT="${CMAKE_SOURCE_DIR}"
)
target_compile_definitions(vendor-tests PUBLIC
    _POSIX_C_SOURCE=200809L
    _DARWIN_C_SOURCE=1
)

add_test(NAME vendor-v7-sources COMMAND vendor-tests)
