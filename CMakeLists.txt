cmake_minimum_required(VERSION 3.16)

project(gamesGUI VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    BoardGame_Framework.h
    XO_Game.h
    XO_Game.cpp
    khamsa.h
    khamsa.cpp
    word_tictactoe.h
    word_tictactoe.cpp
    Numerical.h
    Numerical.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(gamesGUI
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        dic.txt
    )
else()
    if(ANDROID)
        add_library(gamesGUI SHARED
            ${PROJECT_SOURCES}
        )
    else()
        add_executable(gamesGUI
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(gamesGUI PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.gamesGUI)
endif()
set_target_properties(gamesGUI PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS gamesGUI
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(gamesGUI)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/dic.txt ${CMAKE_CURRENT_BINARY_DIR}/dic.txt COPYONLY)
endif()