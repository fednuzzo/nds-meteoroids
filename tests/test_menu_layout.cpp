#include <catch2/catch_test_macros.hpp>

#include "game/menu_layout.h"

namespace {

// Where the menu's box ends.
int menuBottom(const HeadedMenuLayout& layout, std::size_t entries, const UiScale& scale)
{
    return layout.menuTop + menuBoxHeight(entries, layout.lineHeight, scale);
}

} // namespace

TEST_CASE("the ten interface options fit on a window 720 high, with their usual spacing")
{
    const UiScale scale(720);
    const HeadedMenuLayout layout = headedMenuLayout(720, 10, scale);
    REQUIRE(layout.lineHeight == menu_look::entryLineHeight);
    REQUIRE(layout.headingTop >= 0);
    REQUIRE(menuBottom(layout, 10, scale) <= 720);
}

TEST_CASE("the ten interface options fit on the smallest window too")
{
    const int height = UiScale::minWindowHeight;
    const UiScale scale(height);
    const HeadedMenuLayout layout = headedMenuLayout(height, 10, scale);
    REQUIRE(layout.headingTop >= 0);
    REQUIRE(menuBottom(layout, 10, scale) <= height);
}

TEST_CASE("heading and menu are centred together from top to bottom")
{
    const UiScale scale(720);
    const HeadedMenuLayout layout = headedMenuLayout(720, 3, scale);
    const int above = layout.headingTop;
    const int below = 720 - menuBottom(layout, 3, scale);
    REQUIRE(above - below <= 1);
    REQUIRE(below - above <= 1);
    REQUIRE(layout.menuTop
        == layout.headingTop + menu_look::headingFontSize + menu_look::gapBelowHeading);
}

TEST_CASE("a menu too long for the screen draws its lines closer, never closer than the text")
{
    const UiScale scale(720);
    const HeadedMenuLayout fourteen = headedMenuLayout(720, 14, scale);
    REQUIRE(fourteen.lineHeight < menu_look::entryLineHeight);
    REQUIRE(fourteen.lineHeight >= menu_look::entryFontSize);
    REQUIRE(fourteen.headingTop >= menu_look::screenMargin);
    REQUIRE(menuBottom(fourteen, 14, scale) <= 720 - menu_look::screenMargin);

    const HeadedMenuLayout many = headedMenuLayout(720, 40, scale);
    REQUIRE(many.lineHeight == menu_look::entryFontSize);
}

TEST_CASE("a short menu keeps its usual spacing")
{
    const UiScale scale(720);
    REQUIRE(headedMenuLayout(720, 1, scale).lineHeight == menu_look::entryLineHeight);
    REQUIRE(headedMenuLayout(720, 4, scale).lineHeight == menu_look::entryLineHeight);
}
