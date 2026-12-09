# ReUnix project code; not part of original Research Unix V7.

add_executable(v10-curses-test test_curses.c)
target_link_libraries(v10-curses-test PRIVATE v10_curses)
target_compile_definitions(v10-curses-test PRIVATE _POSIX_C_SOURCE=200809L)
target_compile_options(v10-curses-test PRIVATE -Wall -Wextra -Wpedantic -Werror)
add_test(NAME v10-curses COMMAND v10-curses-test)
