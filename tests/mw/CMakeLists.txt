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
