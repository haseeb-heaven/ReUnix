add_executable(mw-shellutil-test
    test_shellutil.c
    ${CMAKE_SOURCE_DIR}/gui/mw/mw_shellutil.c
)
target_include_directories(mw-shellutil-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mw/include)
add_test(NAME mw-shellutil COMMAND mw-shellutil-test)
