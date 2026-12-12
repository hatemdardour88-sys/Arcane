cmake_minimum_required(VERSION 3.24)
project(ARCANE VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets WebEngineWidgets Sql Network)

qt_add_executable(arcane
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/ThemeManager.h
    src/ThemeManager.cpp
)

target_link_libraries(arcane PRIVATE
    Qt6::Widgets
    Qt6::WebEngineWidgets
    Qt6::Sql
    Qt6::Network
)

qt_add_resources(arcane "arcane_assets"
    PREFIX "/"
    FILES assets/arcane.png
)

if(WIN32)
    set(ARCANE_ICON_FILE "${CMAKE_CURRENT_SOURCE_DIR}/assets/arcane.ico")
    configure_file(arcane.rc.in "${CMAKE_CURRENT_BINARY_DIR}/arcane.rc" @ONLY)
    target_sources(arcane PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/arcane.rc")
    set_target_properties(arcane PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

include(CTest)
if(BUILD_TESTING)
    qt_add_executable(arcane_theme_tests
        tests/ThemeManagerTests.cpp
        src/ThemeManager.h
        src/ThemeManager.cpp
    )
    target_include_directories(arcane_theme_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(arcane_theme_tests PRIVATE Qt6::Widgets)
    add_test(NAME arcane_theme_regression COMMAND arcane_theme_tests)
endif()
