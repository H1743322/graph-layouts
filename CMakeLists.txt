cmake_minimum_required(VERSION 3.20)
project(graph-layout LANGUAGES CXX)

option(BUILD_GUI "Build GUI" ON)

set(CMAKE_CXX_EXTENSIONS OFF)
set(graph_warnings -Wall -Wextra -Wpedantic)

add_subdirectory(src/core)

if(BUILD_GUI)
    enable_language(C)
    find_package(glfw3 REQUIRED)
    find_package(OpenGL REQUIRED)

    add_subdirectory(external)
    add_subdirectory(src/app)
endif()
