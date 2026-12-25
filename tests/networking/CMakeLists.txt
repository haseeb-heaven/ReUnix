# ReUnix project code; not part of original Research Unix V7.

add_executable(reunix-net-protocol-test
    test_net_stack.c
    ${CMAKE_SOURCE_DIR}/os/kernel/reunix/net_core.c
    ${CMAKE_SOURCE_DIR}/os/kernel/reunix/net_tcp.c
)
target_include_directories(reunix-net-protocol-test PRIVATE
    ${CMAKE_SOURCE_DIR}/os/kernel/reunix
)
target_compile_options(reunix-net-protocol-test PRIVATE -Wall -Wextra)
add_test(NAME reunix-net-protocol-test COMMAND reunix-net-protocol-test)
