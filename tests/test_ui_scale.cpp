#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/ui_scale.h"

using Catch::Matchers::WithinAbs;

TEST_CASE("at 720 high the interface is drawn at its written size")
{
    const UiScale scale(720);
    REQUIRE_THAT(scale.factor(), WithinAbs(1.0, 1e-6));
    REQUIRE(scale.px(32) == 32);
    REQUIRE(scale.px(96) == 96);
}

TEST_CASE("the interface grows and shrinks with the window's height")
{
    REQUIRE_THAT(UiScale(1440).factor(), WithinAbs(2.0, 1e-6));
    REQUIRE(UiScale(1440).px(32) == 64);

    REQUIRE_THAT(UiScale(360).factor(), WithinAbs(0.5, 1e-6));
    REQUIRE(UiScale(360).px(32) == 16);

    REQUIRE(UiScale(1080).px(18) == 27); // 18 * 1.5
}

TEST_CASE("a scaled size is rounded to the nearest pixel")
{
    const UiScale scale(900); // factor 1.25
    REQUIRE(scale.px(18) == 23); // 22.5 rounds up
    REQUIRE(scale.px(10) == 13); // 12.5 rounds up
    REQUIRE(scale.px(22) == 28); // 27.5 rounds up
}

TEST_CASE("a scaled size is never less than one pixel")
{
    REQUIRE(UiScale(360).px(1) == 1);
    REQUIRE(UiScale(100).px(2) == 1);
    REQUIRE(UiScale(720).px(0) == 1);
}

TEST_CASE("a height that is not a real one gives the written size")
{
    REQUIRE_THAT(UiScale(0).factor(), WithinAbs(1.0, 1e-6));
    REQUIRE_THAT(UiScale(-5).factor(), WithinAbs(1.0, 1e-6));
    REQUIRE(UiScale(0).px(32) == 32);
}

TEST_CASE("the smallest window is 640 by 360, a 16:9 half of 1280 by 720")
{
    REQUIRE(UiScale::minWindowWidth == 640);
    REQUIRE(UiScale::minWindowHeight == 360);
    REQUIRE(UiScale::referenceHeight == 720);
}
