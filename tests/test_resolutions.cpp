#include <catch2/catch_test_macros.hpp>

#include "game/resolutions.h"

#include <vector>

TEST_CASE("four sizes are on offer, smallest first, all 16:9")
{
    REQUIRE(presetResolutions.size() == 4);
    REQUIRE(presetResolutions[0] == Resolution{1280, 720});
    REQUIRE(presetResolutions[3] == Resolution{2560, 1440});
    for (const Resolution& size : presetResolutions) {
        REQUIRE(size.width * 9 == size.height * 16);
    }
}

TEST_CASE("only the sizes smaller than the screen are offered")
{
    // A 2560x1440 screen: the window of the same size would not fit with
    // its title bar.
    REQUIRE(resolutionsThatFit(2560, 1440) == std::vector<Resolution>{
        {1280, 720}, {1600, 900}, {1920, 1080}});
    REQUIRE(resolutionsThatFit(1920, 1200) == std::vector<Resolution>{
        {1280, 720}, {1600, 900}});
    REQUIRE(resolutionsThatFit(3840, 2160).size() == 4);
}

TEST_CASE("a tiny screen still offers the first size, and an unknown one all")
{
    REQUIRE(resolutionsThatFit(1024, 640) == std::vector<Resolution>{{1280, 720}});
    REQUIRE(resolutionsThatFit(0, 0).size() == 4);
    REQUIRE(fitsOnScreen({5000, 5000}, 0, 0));
}

TEST_CASE("Enter goes through the sizes and back to the first")
{
    const std::vector<Resolution> choices = resolutionsThatFit(2560, 1440);
    REQUIRE(nextResolution(choices, {1280, 720}) == Resolution{1600, 900});
    REQUIRE(nextResolution(choices, {1600, 900}) == Resolution{1920, 1080});
    REQUIRE(nextResolution(choices, {1920, 1080}) == Resolution{1280, 720});
}

TEST_CASE("a window dragged to another size moves to the next bigger size")
{
    const std::vector<Resolution> choices = resolutionsThatFit(2560, 1440);
    REQUIRE(nextResolution(choices, {1400, 800}) == Resolution{1600, 900});
    REQUIRE(nextResolution(choices, {700, 400}) == Resolution{1280, 720});
    REQUIRE(nextResolution(choices, {2400, 1300}) == Resolution{1280, 720});
}

TEST_CASE("a size reads as width x height")
{
    REQUIRE(resolutionText({1600, 900}) == "1600x900");
    REQUIRE(resolutionText({1413, 802}) == "1413x802");
}
