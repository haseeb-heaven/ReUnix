cmake_minimum_required(VERSION 3.16)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" REUNIX_VERSION_LINE LIMIT_COUNT 1)
string(STRIP "${REUNIX_VERSION_LINE}" REUNIX_VERSION_LINE)
string(REGEX REPLACE "-[^-]*$" "" REUNIX_VERSION_NUMERIC "${REUNIX_VERSION_LINE}")

project(ReUnix VERSION ${REUNIX_VERSION_NUMERIC} LANGUAGES C)

set(REUNIX_IMAGE_NAME "reunix-${REUNIX_VERSION_NUMERIC}-x86.iso")
message(STATUS "ReUnix version ${REUNIX_VERSION_LINE} (image ${REUNIX_IMAGE_NAME})")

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
add_subdirectory(tests/vendor)

add_test(NAME reunix-info-smoke COMMAND reunix-info)

