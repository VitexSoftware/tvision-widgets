cmake_minimum_required(VERSION 3.16)
project(tvision-widgets VERSION 0.2.3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)
include(GNUInstallDirs)

find_package(tvision CONFIG REQUIRED)

add_library(tvwidgets STATIC
    source/buttons.cpp
    source/checks.cpp
    source/datetime.cpp
    source/display.cpp
    source/field.cpp
    source/i18n.cpp
    source/layout.cpp
    source/lineedit.cpp
    source/pillbox.cpp
    source/spinbox.cpp
    source/tabs.cpp
    source/combobox.cpp
    source/listview.cpp
    source/popup.cpp
    source/scrollarea.cpp
    source/textfold.cpp
    source/theme.cpp
    source/toast.cpp
)
add_library(tvwidgets::tvwidgets ALIAS tvwidgets)
target_include_directories(tvwidgets PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(tvwidgets PUBLIC tvision::tvision)
target_compile_options(tvwidgets PRIVATE -Wall -Wextra)
target_compile_definitions(tvwidgets PRIVATE
    TVW_LOCALEDIR="${CMAKE_INSTALL_FULL_LOCALEDIR}")

add_executable(tvwidgets-gallery examples/gallery/main.cpp)
target_link_libraries(tvwidgets-gallery PRIVATE tvwidgets)
target_compile_options(tvwidgets-gallery PRIVATE -Wall -Wextra)

if(BUILD_TESTING AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt)
    add_subdirectory(tests)
endif()

find_program(MSGFMT msgfmt REQUIRED)
set(TVW_MO ${CMAKE_CURRENT_BINARY_DIR}/locale/cs/LC_MESSAGES/tvision-widgets.mo)
add_custom_command(OUTPUT ${TVW_MO}
    COMMAND ${CMAKE_COMMAND} -E make_directory
        ${CMAKE_CURRENT_BINARY_DIR}/locale/cs/LC_MESSAGES
    COMMAND ${MSGFMT} --check -o ${TVW_MO} ${CMAKE_CURRENT_SOURCE_DIR}/po/cs.po
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/po/cs.po
    VERBATIM)
add_custom_target(tvwidgets-translations ALL DEPENDS ${TVW_MO})

install(TARGETS tvwidgets EXPORT tvision-widgets-targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/tvwidgets DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ${TVW_MO}
    DESTINATION ${CMAKE_INSTALL_LOCALEDIR}/cs/LC_MESSAGES)
install(TARGETS tvwidgets-gallery RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

set(TVW_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/tvision-widgets)
install(EXPORT tvision-widgets-targets NAMESPACE tvwidgets::
    DESTINATION ${TVW_CMAKE_DIR})
include(CMakePackageConfigHelpers)
write_basic_package_version_file(tvision-widgets-config-version.cmake
    COMPATIBILITY SameMinorVersion)
install(FILES cmake/tvision-widgets-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/tvision-widgets-config-version.cmake
    DESTINATION ${TVW_CMAKE_DIR})
configure_file(cmake/tvision-widgets.pc.in tvision-widgets.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/tvision-widgets.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
