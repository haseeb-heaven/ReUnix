add_executable(desktop-registry-test
    test_app_registry.c
    ${CMAKE_SOURCE_DIR}/src/desktop/app_registry.c
)
target_include_directories(desktop-registry-test PRIVATE ${CMAKE_SOURCE_DIR}/include)
add_test(NAME desktop-registry COMMAND desktop-registry-test)
