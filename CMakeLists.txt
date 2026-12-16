cmake_minimum_required(VERSION 3.16)

project(MyProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Console target (default, MinGW/wine friendly) ---
file(GLOB CONSOLE_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(FILTER CONSOLE_SOURCES EXCLUDE REGEX ".*/(gui_main|mainwindow)\\.cpp$")

add_executable(myproject ${CONSOLE_SOURCES})

target_include_directories(myproject PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_target_properties(myproject PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
    SUFFIX ".exe"
)

# --- Optional Qt6 GUI target (native Qt shell; not MinGW/wine flow) ---
option(BUILD_GUI "Build Qt6 GUI version" OFF)

if(BUILD_GUI)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/src)

    file(GLOB GUI_GAME_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
    list(FILTER GUI_GAME_SOURCES EXCLUDE REGEX ".*/(main|gui_main|mainwindow)\\.cpp$")

    add_executable(gamesGUI
        src/gui_main.cpp
        src/mainwindow.cpp
        include/mainwindow.h
        src/mainwindow.ui
        ${GUI_GAME_SOURCES}
    )

    target_include_directories(gamesGUI PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    target_link_libraries(gamesGUI PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

    set_target_properties(gamesGUI PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
    )
endif()
