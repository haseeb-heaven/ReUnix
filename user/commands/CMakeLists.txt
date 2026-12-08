# ReUnix project code; not part of original Research Unix V7.

set(REUNIX_V10_SINGLE_COMMANDS
    cut
    paste
    head
    tail
    fold
    expand
    unexpand
    fmt
    xargs
    dirname
    printenv
    strings
    seq
    printf
    id
    groups
    vmstat
    renice
    cpio
)

foreach(cmd IN LISTS REUNIX_V10_SINGLE_COMMANDS)
    add_executable(cmd_${cmd} ${cmd}.c)
    set_target_properties(cmd_${cmd} PROPERTIES OUTPUT_NAME ${cmd})
    target_compile_features(cmd_${cmd} PRIVATE c_std_11)
    target_compile_definitions(cmd_${cmd} PRIVATE _POSIX_C_SOURCE=200809L)
    target_compile_options(cmd_${cmd} PRIVATE -Wall -Wextra -Wpedantic -Werror)
endforeach()

add_executable(cmd_compress compress/compress.c)
set_target_properties(cmd_compress PROPERTIES OUTPUT_NAME compress)
target_compile_features(cmd_compress PRIVATE c_std_11)
target_compile_definitions(cmd_compress PRIVATE _POSIX_C_SOURCE=200809L)
target_compile_options(cmd_compress PRIVATE -Wall -Wextra -Wpedantic -Werror)
