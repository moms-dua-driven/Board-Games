cmake_minimum_required(VERSION 3.20)

# Variables
set(PROJECT_NAME MyProject)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Project configuration
project(${PROJECT_NAME} VERSION 1.0 LANGUAGES CXX)

# Find source files recursively
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")

# Executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Binary output directory (project root/bin)
set_target_properties(
    ${PROJECT_NAME}
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)

# Include directories
target_include_directories(
    ${PROJECT_NAME}
    PRIVATE "${CMAKE_SOURCE_DIR}/include"
)

# Windows/MinGW: static link to avoid missing runtime DLLs under Wine
if(MINGW OR CMAKE_CXX_COMPILER MATCHES "mingw|w64")
    target_link_options(${PROJECT_NAME} PRIVATE -static)
    target_link_libraries(
        ${PROJECT_NAME}
        PRIVATE
            gdi32
            user32
            kernel32
            comdlg32
            ole32
            uuid
            pthread
            mcfgthread
    )
endif()
