find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(tvwidgets-test
    combobox_test.cpp
    field_test.cpp
    pillbox_test.cpp
    popup_test.cpp
    scrollarea_test.cpp
    tabs_test.cpp
    toast_test.cpp
    widgets_test.cpp
)
target_link_libraries(tvwidgets-test PRIVATE tvwidgets GTest::gtest_main)
target_compile_options(tvwidgets-test PRIVATE -Wall -Wextra)
gtest_discover_tests(tvwidgets-test)
