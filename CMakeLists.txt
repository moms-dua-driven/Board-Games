cmake_minimum_required(VERSION 3.16)

project(MyProject VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(BUILD_QT_GUI "Build the Qt HTML GUI" ON)

set(PROJECT_SOURCES
    src/main.cpp
    src/XO_Game.cpp
    src/InfinityXO.cpp
    src/Numerical.cpp
    src/SUS.cpp
    "src/Four in a row.cpp"
    src/khamsa.cpp
    src/word_tictactoe.cpp
    src/MisereXO.cpp
    src/Pyramid.cpp
    src/MemoryXO.cpp
    src/DiamondXO.cpp
    src/fourXfour.cpp
)

add_executable(MyProject ${PROJECT_SOURCES})

target_include_directories(MyProject PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(WIN32)
    target_link_libraries(MyProject PRIVATE gdi32 user32 kernel32)
endif()

set_target_properties(MyProject PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin"
)

if(BUILD_QT_GUI)
    find_package(Qt6 QUIET COMPONENTS Core Gui Widgets WebEngineWidgets WebChannel)

    if(Qt6_FOUND)
        set(CMAKE_AUTOMOC ON)
        set(CMAKE_AUTORCC ON)

        add_executable(BoardGamesGui
            src/GuiMain.cpp
            src/GuiController.cpp
            src/XO_Game.cpp
            src/InfinityXO.cpp
            src/Numerical.cpp
            src/SUS.cpp
            "src/Four in a row.cpp"
            src/khamsa.cpp
            src/word_tictactoe.cpp
            src/MisereXO.cpp
            src/Pyramid.cpp
            src/MemoryXO.cpp
            src/DiamondXO.cpp
            src/fourXfour.cpp
            include/GuiController.h
            gui/gui.qrc
        )

        target_include_directories(BoardGamesGui PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
        )

        target_link_libraries(BoardGamesGui PRIVATE
            Qt6::Core
            Qt6::Gui
            Qt6::Widgets
            Qt6::WebEngineWidgets
            Qt6::WebChannel
        )

        set_target_properties(BoardGamesGui PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin"
            WIN32_EXECUTABLE TRUE
        )
    else()
        message(STATUS "Qt6 GUI skipped: Qt6 Widgets/WebEngine/WebChannel not found")
    endif()
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/dic.txt")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/dic.txt"
        "${CMAKE_CURRENT_BINARY_DIR}/dic.txt"
        COPYONLY
    )
endif()