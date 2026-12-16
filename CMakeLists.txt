cmake_minimum_required(VERSION 3.16)

project(MyProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB SOURCES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(myproject ${SOURCES})

target_include_directories(myproject PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_target_properties(myproject PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
    SUFFIX ".exe"
)
