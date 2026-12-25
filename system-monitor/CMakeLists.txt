# ReUnix project code; not part of original Research Unix V7.

add_library(umonitor STATIC
    core/monitor.c
    core/sampler.c
    core/process.c
    core/cpu.c
    core/memory.c
    core/storage.c
    core/network.c
    core/system_info.c
    backends/unix_kernel.c
    backends/process_backend.c
    backends/memory_backend.c
    backends/storage_backend.c
    backends/network_backend.c
    ui/dashboard.c
    ui/process_view.c
    ui/cpu_view.c
    ui/memory_view.c
    ui/storage_view.c
    ui/network_view.c
    ui/graphs.c
)

target_include_directories(umonitor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/gui/ude/include
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(umonitor PUBLIC ude_core)

target_compile_definitions(umonitor PUBLIC
    _POSIX_C_SOURCE=200809L
    _DARWIN_C_SOURCE=1
)

foreach(umon_test IN ITEMS cpu memory process storage network monitor)
    add_executable(umonitor-test-${umon_test}
        tests/test_${umon_test}.c
    )
    target_link_libraries(umonitor-test-${umon_test} PRIVATE umonitor)
    add_test(NAME umonitor-${umon_test} COMMAND umonitor-test-${umon_test})
endforeach()
