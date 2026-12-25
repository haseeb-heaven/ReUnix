# ReUnix project code; not part of original Research Unix V7.

add_executable(reunix-auth-test
    test_auth.c
    ${CMAKE_SOURCE_DIR}/os/user/v7_auth.c
)
target_include_directories(reunix-auth-test PRIVATE ${CMAKE_SOURCE_DIR}/os/user/libauth)
target_compile_options(reunix-auth-test PRIVATE -Wall -Wextra -Wpedantic -Werror)
if(UNIX AND NOT APPLE)
    find_library(REUNIX_CRYPT_LIBRARY crypt)
    if(REUNIX_CRYPT_LIBRARY)
        target_link_libraries(reunix-auth-test PRIVATE ${REUNIX_CRYPT_LIBRARY})
    endif()
endif()
add_test(NAME reunix-auth COMMAND reunix-auth-test)

add_test(NAME reunix-pwhash
    COMMAND /bin/sh "${CMAKE_CURRENT_SOURCE_DIR}/test_pwhash.sh" "$<TARGET_FILE:reunix-pwhash>")
