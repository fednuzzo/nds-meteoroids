#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/shield_icon.h"

#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

bool same(Rgb a, Rgb b)
{
    return std::abs(a.red - b.red) < 1e-5f && std::abs(a.green - b.green) < 1e-5f
        && std::abs(a.blue - b.blue) < 1e-5f;
}

} // namespace

TEST_CASE("the shield's icon is green while the shield is charged")
{
    const Shield shield;
    REQUIRE(same(shieldIconColour(shield), shield_icon::charged));
}

TEST_CASE("while the shield charges the icon goes from red to yellow")
{
    Shield shield;
    shield.hit({0.0f, 0.0f, -1.0f});
    REQUIRE(same(shieldIconColour(shield), shield_icon::spent));

    shield.update(5.0f, Difficulty::Normal); // half charged
    const Rgb half = shieldIconColour(shield);
    REQUIRE_THAT(half.red, WithinAbs((shield_icon::spent.red + shield_icon::nearly.red) / 2.0f, 1e-4));
    REQUIRE_THAT(half.green, WithinAbs((shield_icon::spent.green + shield_icon::nearly.green) / 2.0f, 1e-4));

    shield.update(4.99f, Difficulty::Normal); // all but full: nearly yellow
    const Rgb nearlyFull = shieldIconColour(shield);
    REQUIRE(std::abs(nearlyFull.green - shield_icon::nearly.green) < 0.01f);

    shield.update(0.1f, Difficulty::Normal); // full: green again
    REQUIRE(same(shieldIconColour(shield), shield_icon::charged));
}

TEST_CASE("the icon is a shield: flat on top, pointed at the bottom middle, the same on both sides, convex")
{
    const std::vector<IconPoint> outline = shieldIconOutline();
    REQUIRE(outline.size() >= 8);
    float lowest = 0.0f;
    for (const IconPoint& point : outline) {
        REQUIRE(point.across >= -1e-5f);
        REQUIRE(point.across <= 1.0f + 1e-5f);
        REQUIRE(point.down >= -1e-5f);
        REQUIRE(point.down <= 1.0f + 1e-5f);
        lowest = std::max(lowest, point.down);
    }
    REQUIRE_THAT(lowest, WithinAbs(1.0, 1e-5));
    // The lowest point is in the middle.
    for (const IconPoint& point : outline) {
        if (point.down > 1.0f - 1e-4f) {
            REQUIRE_THAT(point.across, WithinAbs(0.5, 1e-4));
        }
    }
    // Every point has its mirror.
    for (const IconPoint& point : outline) {
        bool mirrored = false;
        for (const IconPoint& other : outline) {
            mirrored = mirrored
                || (std::abs(other.across - (1.0f - point.across)) < 1e-4f
                    && std::abs(other.down - point.down) < 1e-4f);
        }
        REQUIRE(mirrored);
    }
    // Convex: going round, it always turns the same way.
    const std::size_t count = outline.size();
    for (std::size_t i = 0; i < count; ++i) {
        const IconPoint& a = outline[i];
        const IconPoint& b = outline[(i + 1) % count];
        const IconPoint& c = outline[(i + 2) % count];
        const float turn = (b.across - a.across) * (c.down - b.down) - (b.down - a.down) * (c.across - b.across);
        REQUIRE(turn >= -1e-6f);
    }
}

TEST_CASE("the warning shows only while the ship is out of the defence sphere")
{
    REQUIRE(showShieldWarning(false));
    REQUIRE_FALSE(showShieldWarning(true));
}

TEST_CASE("the warning is a triangle point up, with its exclamation mark inside it")
{
    using namespace shield_warning;
    const std::vector<IconPoint> corners = shieldWarningTriangle();
    REQUIRE(corners.size() == 3u);
    REQUIRE(corners[0].across == 0.5f);
    REQUIRE(corners[0].down == 0.0f);
    REQUIRE(corners[1].down == 1.0f);
    REQUIRE(corners[2].down == 1.0f);
    REQUIRE(corners[1].across == 1.0f - corners[2].across); // the same on both sides

    // The bar above the dot, both within the triangle: at height `down` the
    // triangle is `down` wide round the middle, so the mark must be narrower.
    REQUIRE(markTop < markBottom);
    REQUIRE(markBottom < dotAt);
    REQUIRE(dotAt < 1.0f);
    REQUIRE(markThickness < markTop);
    // Yellow: much red and green, little blue.
    REQUIRE(colour.red > 0.9f);
    REQUIRE(colour.green > 0.7f);
    REQUIRE(colour.blue < 0.3f);
}
