# ==============================================================================
# CMakeLists for building unit tests
# ==============================================================================
cmake_minimum_required(VERSION 3.15)
project(test)

# ------------------------------------------------------------------------------
# Include common Printemps configuration
# - Sets compiler options, OpenMP, C++17 standard
# - Provides the helper function configure_printemps_target()
# ------------------------------------------------------------------------------
if(NOT DEFINED TOP_DIR)
    get_filename_component(TOP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
endif()
include(${TOP_DIR}/cmake/common.cmake)

# ------------------------------------------------------------------------------
# Override optimization level to -O1 for test targets in Release builds
# to reduce compilation time
# ------------------------------------------------------------------------------
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(MSVC)
        string(REGEX REPLACE "/O[0-9fasts]+" "" COMMON_COMPILE_OPTIONS "${COMMON_COMPILE_OPTIONS}")
        list(APPEND COMMON_COMPILE_OPTIONS /O1)
    else()
        list(FILTER COMMON_COMPILE_OPTIONS EXCLUDE REGEX "^-O[0-9fasts]+")
        list(APPEND COMMON_COMPILE_OPTIONS -O1)
        string(REGEX REPLACE "-O[0-9fasts]+" "-O1" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
    endif()
endif()

# ------------------------------------------------------------------------------
# Enable CTest for running tests
# ------------------------------------------------------------------------------
enable_testing()

# Find Threads package (cross-platform thread support matching master branch)
find_package(Threads REQUIRED)

# ------------------------------------------------------------------------------
# Directory for GoogleTest XML results and temporary test work files
# ------------------------------------------------------------------------------
set(RESULT_DIR ${CMAKE_BINARY_DIR}/result)
file(MAKE_DIRECTORY ${RESULT_DIR})

set(WORK_DIR ${CMAKE_BINARY_DIR}/work)
file(MAKE_DIRECTORY ${WORK_DIR})

# ------------------------------------------------------------------------------
# Fetch GoogleTest
# ------------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# ------------------------------------------------------------------------------
# Copy test data (tests expect relative paths)
# ------------------------------------------------------------------------------
file(COPY ${TOP_DIR}/test/dat DESTINATION ${CMAKE_BINARY_DIR})

# ------------------------------------------------------------------------------
# Automatically detect test groups and create targets
# ------------------------------------------------------------------------------
set(TEST_GROUPS "" CACHE STRING "Semicolon-separated list of test groups to include (empty for all)")

file(GLOB TEST_GROUP_DIRS RELATIVE ${TOP_DIR}/test ${TOP_DIR}/test/*)

foreach(group ${TEST_GROUP_DIRS})
    if(NOT IS_DIRECTORY ${TOP_DIR}/test/${group})
        continue()
    endif()

    if(TEST_GROUPS AND NOT group IN_LIST TEST_GROUPS)
        continue()
    endif()

    file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS
        ${TOP_DIR}/test/${group}/*.cpp
    )
    if(NOT TEST_SOURCES)
        continue()
    endif()

    set(test_target test_${group})
    add_executable(${test_target} ${TEST_SOURCES})

    # Apply common Printemps configuration (include dirs, compile options, OpenMP, static linking)
    configure_printemps_target(${test_target})

    target_include_directories(${test_target} PRIVATE ${TOP_DIR}/test)
    target_compile_definitions(${test_target} PRIVATE
        PRINTEMPS_TEST_WORK_DIRECTORY="${WORK_DIR}"
    )

    if(test_target STREQUAL "test_extra")
        target_include_directories(${test_target} PRIVATE ${TOP_DIR})
    endif()

    # Link GoogleTest libraries (Threads::Threads resolves pthread on Unix and native threads on Windows)
    target_link_libraries(${test_target}
        PRIVATE
            GTest::gtest_main
            Threads::Threads
    )

    # Register test with CTest
    add_test(
        NAME ${test_target}
        COMMAND ${test_target}
            --gtest_output=xml:${RESULT_DIR}/${test_target}.xml
    )
endforeach()
