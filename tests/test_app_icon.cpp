#include <catch2/catch_test_macros.hpp>

#include "game/app_icon.h"
#include "game/sphere_mesh.h"

#include <algorithm>
#include <cmath>

TEST_CASE("the coarse grid's points come first in the finer grid")
{
    const SphereMesh coarse = makeSphereMesh(app_icon::wireSplits);
    const SphereMesh fine = makeSphereMesh(3);
    REQUIRE(fine.points.size() > coarse.points.size());
    for (std::size_t i = 0; i < coarse.points.size(); ++i) {
        REQUIRE(fine.points[i].x == coarse.points[i].x);
        REQUIRE(fine.points[i].y == coarse.points[i].y);
        REQUIRE(fine.points[i].z == coarse.points[i].z);
    }
}

TEST_CASE("the icon's wireframe lies inside the rounded square, and is centred")
{
    const AppIcon icon = makeAppIcon();
    REQUIRE(icon.lines.size() > 100);
    float left = 1.0f;
    float right = 0.0f;
    float top = 1.0f;
    float bottom = 0.0f;
    for (const IconLine& line : icon.lines) {
        REQUIRE(insideTile(icon, line.x0, line.y0));
        REQUIRE(insideTile(icon, line.x1, line.y1));
        REQUIRE(line.nearness >= 0.0f);
        REQUIRE(line.nearness <= 1.0f);
        left = std::min({left, line.x0, line.x1});
        right = std::max({right, line.x0, line.x1});
        top = std::min({top, line.y0, line.y1});
        bottom = std::max({bottom, line.y0, line.y1});
    }
    // As wide or as tall as its share, and centred on both.
    const float widest = std::max(right - left, bottom - top);
    REQUIRE(widest > app_icon::rockShare * app_icon::tileSize * 0.98f);
    REQUIRE(widest < app_icon::rockShare * app_icon::tileSize * 1.02f);
    REQUIRE(std::abs((left + right) / 2.0f - 0.5f) < 0.06f);
    REQUIRE(std::abs((top + bottom) / 2.0f - 0.5f) < 0.06f);
}

TEST_CASE("the icon's stars sit inside the rounded square")
{
    const AppIcon icon = makeAppIcon();
    REQUIRE(icon.stars.size() == static_cast<std::size_t>(app_icon::starCount));
    for (const IconStar& star : icon.stars) {
        REQUIRE(insideTile(icon, star.x, star.y));
    }
}

TEST_CASE("the rounded square leaves its corners out")
{
    const AppIcon icon = makeAppIcon();
    REQUIRE(insideTile(icon, 0.5f, 0.5f));
    REQUIRE_FALSE(insideTile(icon, icon.tileLeft + 0.001f, icon.tileTop + 0.001f));
    REQUIRE_FALSE(insideTile(icon, 0.02f, 0.5f));
}

TEST_CASE("the icon is always the same")
{
    const AppIcon first = makeAppIcon();
    const AppIcon second = makeAppIcon();
    REQUIRE(first.lines.size() == second.lines.size());
    for (std::size_t i = 0; i < first.lines.size(); ++i) {
        REQUIRE(first.lines[i].x0 == second.lines[i].x0);
        REQUIRE(first.lines[i].y1 == second.lines[i].y1);
    }
}
