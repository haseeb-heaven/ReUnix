add_executable(umate-wm-test
    test_umate_wm.c
    ${CMAKE_SOURCE_DIR}/gui/mate/umate_wm.c
)
target_include_directories(umate-wm-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mate/include)
add_test(NAME umate-wm COMMAND umate-wm-test)

add_executable(umate-theme-test
    test_umate_theme.c
    ${CMAKE_SOURCE_DIR}/gui/mate/umate_theme.c
)
target_include_directories(umate-theme-test PRIVATE ${CMAKE_SOURCE_DIR}/gui/mate/include)
add_test(NAME umate-theme COMMAND umate-theme-test)
