cmake_minimum_required(VERSION 3.25)

project(Meteoroids LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# raylib is downloaded and built together with the game, at a fixed version.
# The archive is checked against its SHA-256: a different archive stops the build.
include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.2.tar.gz
    URL_HASH SHA256=df7a13129b1bec9e73a6962efff170beba310ee6eab8f94cd000b7316b4db5ee
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

add_executable(meteoroids src/main.cpp)
target_link_libraries(meteoroids PRIVATE raylib)

if(APPLE)
    target_link_libraries(meteoroids PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework OpenGL"
    )
endif()

# Tests: Catch2 is downloaded the same way as raylib, at a fixed version.
# The tests never open a window: they only check plain game logic.
FetchContent_Declare(
    Catch2
    URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
    URL_HASH SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(Catch2)

enable_testing()

add_executable(meteoroids_tests tests/test_example.cpp)
target_link_libraries(meteoroids_tests PRIVATE Catch2::Catch2WithMain)

# Registers every TEST_CASE with CTest, so `ctest` runs them all.
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(meteoroids_tests)
