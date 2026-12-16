#include <catch2/catch_test_macros.hpp>

#include "game/resource_paths.h"

TEST_CASE("inside the app the files are in Contents/Resources")
{
    REQUIRE(resourceDirectory("/Applications/Meteoroids.app/Contents/MacOS")
        == std::filesystem::path("/Applications/Meteoroids.app/Contents/Resources"));
}

TEST_CASE("the executable's folder may end with a slash, as raylib gives it")
{
    REQUIRE(resourceDirectory("/Applications/Meteoroids.app/Contents/MacOS/")
        == std::filesystem::path("/Applications/Meteoroids.app/Contents/Resources"));
}

TEST_CASE("out of an app the files sit next to the executable")
{
    REQUIRE(resourceDirectory("/Users/someone/meteoroids/build/")
        == std::filesystem::path("/Users/someone/meteoroids/build/"));
    REQUIRE(resourceDirectory("/somewhere/MacOS") == std::filesystem::path("/somewhere/MacOS"));
}
