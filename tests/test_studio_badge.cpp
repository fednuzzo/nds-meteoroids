#include <catch2/catch_test_macros.hpp>

#include "game/studio_badge.h"

#include <string>

namespace {

// The logo's own proportions: 461 pixels wide, 256 high.
constexpr float logoAspect = 461.0f / 256.0f;

} // namespace

TEST_CASE("the studio badge says who made the game")
{
    REQUIRE(std::string(studio.name) == "Nuzzo Dev Studio");
    REQUIRE(std::string(studio.website) == "nuzzodevstudio.com");
    REQUIRE(std::string(studio.logoFile) == "assets/images/nds-monogram.png");
}

TEST_CASE("the studio badge shows on the title screen only")
{
    REQUIRE(showsStudioBadge(Screen::Title));
    REQUIRE_FALSE(showsStudioBadge(Screen::Debug));
    REQUIRE_FALSE(showsStudioBadge(Screen::ChooseDifficulty));
    REQUIRE_FALSE(showsStudioBadge(Screen::Briefing));
    REQUIRE_FALSE(showsStudioBadge(Screen::Mission));
}

TEST_CASE("the badge sits in the bottom-left corner, on the margins")
{
    const StudioBadgeLayout layout = studioBadgeLayout(UiScale(720), 720, logoAspect);

    REQUIRE(layout.logo.x == 20);
    REQUIRE(layout.logo.y + layout.logo.height == 720 - 20);
}

TEST_CASE("at 720 the logo is 48 high and keeps its proportions")
{
    const StudioBadgeLayout layout = studioBadgeLayout(UiScale(720), 720, logoAspect);

    REQUIRE(layout.logo.height == 48);
    REQUIRE(layout.logo.width == 86); // 48 x 461 / 256, rounded
}

TEST_CASE("the name and the website stand beside the logo, centred on it")
{
    const StudioBadgeLayout layout = studioBadgeLayout(UiScale(720), 720, logoAspect);

    REQUIRE(layout.textLeft == layout.logo.x + layout.logo.width + 12);
    REQUIRE(layout.nameSize == 20);
    REQUIRE(layout.websiteSize == 14);
    REQUIRE(layout.websiteTop == layout.nameTop + 20 + 4);

    // The space above the name and below the website is the same, give or
    // take a pixel.
    const int above = layout.nameTop - layout.logo.y;
    const int below = (layout.logo.y + layout.logo.height) - (layout.websiteTop + layout.websiteSize);
    REQUIRE(above - below >= -1);
    REQUIRE(above - below <= 1);
}

TEST_CASE("on a window twice as high the badge is twice as big")
{
    const StudioBadgeLayout small = studioBadgeLayout(UiScale(720), 720, logoAspect);
    const StudioBadgeLayout big = studioBadgeLayout(UiScale(1440), 1440, logoAspect);

    REQUIRE(big.logo.height == 2 * small.logo.height);
    REQUIRE(big.logo.x == 2 * small.logo.x);
    REQUIRE(big.nameSize == 2 * small.nameSize);
    REQUIRE(big.websiteSize == 2 * small.websiteSize);
    REQUIRE(big.logo.y + big.logo.height == 1440 - 40);
}

TEST_CASE("without a logo the text starts at the margin, on the bottom")
{
    const StudioBadgeLayout layout = studioBadgeLayout(UiScale(720), 720, 0.0f);

    REQUIRE(layout.logo.width == 0);
    REQUIRE(layout.logo.height == 0);
    REQUIRE(layout.textLeft == 20);
    REQUIRE(layout.websiteTop + layout.websiteSize == 720 - 20);
    REQUIRE(layout.websiteTop == layout.nameTop + 20 + 4);
}
