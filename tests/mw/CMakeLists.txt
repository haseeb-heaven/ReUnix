add_executable(mw-shellutil-test
    test_shellutil.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_shellutil.c
)
target_include_directories(mw-shellutil-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-shellutil COMMAND mw-shellutil-test)

add_executable(mw-tar-test
    test_tar.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_tar.c
)
target_include_directories(mw-tar-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-tar COMMAND mw-tar-test)

add_executable(mw-calutil-test
    test_calutil.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_calutil.c
)
target_include_directories(mw-calutil-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-calutil COMMAND mw-calutil-test)

add_executable(mw-calcutil-test
    test_calcutil.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_calcutil.c
)
target_include_directories(mw-calcutil-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-calcutil COMMAND mw-calcutil-test)

add_executable(mw-mouse-test
    test_mouse_host.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_inpututil.c
)
target_include_directories(mw-mouse-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-mouse COMMAND mw-mouse-test)

add_executable(mw-editbuf-test
    test_editbuf.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_editbuf.c
)
target_include_directories(mw-editbuf-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-editbuf COMMAND mw-editbuf-test)

add_executable(mw-theme-test
    test_theme.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_theme.c
)
target_include_directories(mw-theme-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-theme COMMAND mw-theme-test)

add_executable(mw-config-test
    test_config.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_config.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_theme.c
)
target_include_directories(mw-config-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-config COMMAND mw-config-test)

add_executable(mw-auth-test
    test_auth.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_auth.c
)
target_include_directories(mw-auth-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-auth COMMAND mw-auth-test)

add_executable(mw-wm-test
    test_wm.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_wm.c
)
target_include_directories(mw-wm-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-wm COMMAND mw-wm-test)

add_executable(mw-catalog-test
    test_catalog.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_catalog.c
)
target_include_directories(mw-catalog-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-catalog COMMAND mw-catalog-test)
