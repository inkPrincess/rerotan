include(GoogleTest)

add_executable(rero_tests)

add_subdirectory(source)

target_link_libraries(rero_tests
    PRIVATE
        rero::core
        rero::options
        GTest::gtest_main
)

gtest_discover_tests(rero_tests)