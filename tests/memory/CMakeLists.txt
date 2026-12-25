# ReUnix project code; not part of original Research Unix V7.

add_executable(reunix-allocator-invariants
    test_allocator_invariants.c
    ${CMAKE_SOURCE_DIR}/os/kernel/sys/malloc.c
)
target_compile_definitions(reunix-allocator-invariants PRIVATE
    malloc=reunix_map_malloc
    mfree=reunix_map_mfree
)
target_compile_options(reunix-allocator-invariants PRIVATE
    -fcommon
    -fno-builtin
    $<$<OR:$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>:-Wno-incompatible-library-redeclaration>
    $<$<C_COMPILER_ID:GNU>:-Wno-builtin-declaration-mismatch>
)
add_test(NAME reunix-allocator-invariants COMMAND reunix-allocator-invariants)

add_executable(reunix-mem-discovery-invariants
    test_mem_discovery_invariants.c
)
target_include_directories(reunix-mem-discovery-invariants PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)
add_test(NAME reunix-mem-discovery-invariants COMMAND reunix-mem-discovery-invariants)
