# FetchContent configuration for third-party dependencies.
include_guard(GLOBAL)
include(FetchContent)

# Versions are configurable from the command line, for example:
# cmake -S . -B build -DDEPS_GTEST_TAG=v1.15.0
set(DEPS_GTEST_TAG "v1.15.0" CACHE STRING "GoogleTest release tag")
set(DEPS_SPDLOG_TAG "v1.14.1" CACHE STRING "spdlog release tag")

# Avoid building GoogleMock and installing GoogleTest as part of this project.
set(BUILD_GMOCK OFF CACHE BOOL "Build GoogleMock" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "Install GoogleTest" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "Use shared CRT on Windows" FORCE)

# DOWNLOAD_EXTRACT_TIMESTAMP is available starting with CMake 3.24.
# Set the policy when available while keeping compatibility with CMake 3.20.
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(
    googletest
    URL "https://github.com/google/googletest/archive/refs/tags/${DEPS_GTEST_TAG}.zip"
)

FetchContent_Declare(
    spdlog
    URL "https://github.com/gabime/spdlog/archive/refs/tags/${DEPS_SPDLOG_TAG}.zip"
)

FetchContent_MakeAvailable(googletest spdlog)

# Make GoogleTest's CTest integration available to tests/CMakeLists.txt.
include(CTest)
include(GoogleTest)

message(STATUS "Dependencies: googletest=${DEPS_GTEST_TAG}, spdlog=${DEPS_SPDLOG_TAG}")
