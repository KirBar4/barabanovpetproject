cmake_minimum_required(VERSION 3.20)

project(barabanovpetproject
    VERSION 1.0.0
    DESCRIPTION "Science calculator"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep generated executables and libraries in predictable directories.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Dependencies.cmake")

add_subdirectory(src)
add_subdirectory(tests)

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
