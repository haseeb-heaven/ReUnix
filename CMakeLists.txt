cmake_minimum_required(VERSION 3.16)
project(ReUnix VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_executable(reunix-info
    src/reunix_info.c
)
target_include_directories(reunix-info PRIVATE include)

add_subdirectory(gui/ude)

enable_testing()
add_subdirectory(tests/ude)

add_test(NAME reunix-info-smoke COMMAND reunix-info)

