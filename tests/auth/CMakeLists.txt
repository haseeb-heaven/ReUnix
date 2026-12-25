# ReUnix project code; not part of original Research Unix V7.

add_executable(reunix-auth-test
    test_auth.c
    ${CMAKE_SOURCE_DIR}/os/user/v7_auth.c
)
target_include_directories(reunix-auth-test PRIVATE ${CMAKE_SOURCE_DIR}/os/user/libauth)
target_compile_options(reunix-auth-test PRIVATE -Wall -Wextra -Wpedantic -Werror)
add_test(NAME reunix-auth COMMAND reunix-auth-test)
