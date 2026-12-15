#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/planet.h"

#include <cmath>

using Catch::Matchers::WithinAbs;

namespace {

constexpr float radius = 20.0f;
const Vec3 centre{0.0f, 0.0f, 0.0f};
constexpr unsigned int seed = 5;

// Coarser planets than the scene's, quicker to build in a test.
Planet planetOf(PlanetKind kind)
{
    return makePlanet(recipeFor(kind), centre, radius, seed, 4);
}

bool sameColour(Rgb a, Rgb b)
{
    return std::abs(a.red - b.red) < 1e-4f && std::abs(a.green - b.green) < 1e-4f
        && std::abs(a.blue - b.blue) < 1e-4f;
}

void requireWellMade(const PlanetSurface& surface)
{
    REQUIRE(surface.normals.size() == surface.points.size());
    REQUIRE(surface.colours.size() == surface.points.size());
    for (const Vec3& normal : surface.normals) {
        REQUIRE_THAT(length(normal), WithinAbs(1.0, 1e-4));
    }
    for (const Rgb& colour : surface.colours) {
        REQUIRE(colour.red >= 0.0f);
        REQUIRE(colour.red <= 1.0f);
        REQUIRE(colour.green >= 0.0f);
        REQUIRE(colour.green <= 1.0f);
        REQUIRE(colour.blue >= 0.0f);
        REQUIRE(colour.blue <= 1.0f);
    }
}

} // namespace

TEST_CASE("every kind of planet is well made, and knows its kind")
{
    for (PlanetKind kind : {PlanetKind::Earth, PlanetKind::Rocky, PlanetKind::Gas, PlanetKind::Ice}) {
        const Planet planet = planetOf(kind);
        REQUIRE(planet.kind == kind);
        REQUIRE((planet.land.points.size() + planet.sea.points.size()) > 0);
        requireWellMade(planet.land);
        requireWellMade(planet.sea);
    }
}

TEST_CASE("a rocky planet has no sea, and its craters are bowls with a rim")
{
    const PlanetRecipe recipe = recipeFor(PlanetKind::Rocky);
    const Planet planet = planetOf(PlanetKind::Rocky);
    REQUIRE(planet.sea.points.empty());
    REQUIRE_FALSE(planet.land.points.empty());

    const std::vector<Crater> craters = cratersOf(recipe, seed);
    REQUIRE(craters.size() == static_cast<std::size_t>(recipe.craterCount));
    for (const Crater& crater : craters) {
        REQUIRE(crater.size >= recipe.smallestCrater);
        REQUIRE(crater.size <= recipe.largestCrater);
        // The crater's own shape: lowest at its centre, raised at its edge,
        // nothing far away from it.
        const std::vector<Crater> one{crater};
        const float atCentre = craterShape(one, recipe.craterDepth, crater.direction);
        REQUIRE(atCentre < 0.0f);
        const Vec3 side = normalized(cross(crater.direction, {0.3f, 1.0f, 0.2f}));
        const float angle = crater.size; // at the edge
        const Vec3 atEdge = crater.direction * std::cos(angle) + side * std::sin(angle);
        REQUIRE(craterShape(one, recipe.craterDepth, atEdge) > 0.0f);
        const Vec3 farAway = crater.direction * -1.0f;
        REQUIRE(craterShape(one, recipe.craterDepth, farAway) == 0.0f);
    }
}

TEST_CASE("the same seed gives the same craters")
{
    const PlanetRecipe recipe = recipeFor(PlanetKind::Rocky);
    const std::vector<Crater> first = cratersOf(recipe, 9);
    const std::vector<Crater> second = cratersOf(recipe, 9);
    for (std::size_t i = 0; i < first.size(); ++i) {
        REQUIRE(first[i].direction.x == second[i].direction.x);
        REQUIRE(first[i].size == second[i].size);
    }
}

TEST_CASE("a gas planet has no land, and its colours change with latitude")
{
    const Planet planet = planetOf(PlanetKind::Gas);
    REQUIRE(planet.land.points.empty());
    REQUIRE_FALSE(planet.sea.points.empty());

    // Its colours differ from one latitude to another: count how many
    // distinct ones there are along a meridian.
    int changes = 0;
    Rgb previous{-1.0f, -1.0f, -1.0f};
    for (std::size_t i = 0; i < planet.sea.points.size(); ++i) {
        const Rgb colour = planet.sea.colours[i];
        if (!sameColour(colour, previous)) {
            ++changes;
        }
        previous = colour;
    }
    REQUIRE(changes > 100);

    // Its colours are warm: more red than blue.
    for (const Rgb& colour : planet.sea.colours) {
        REQUIRE(colour.red > colour.blue);
    }
}

TEST_CASE("an icy planet is all whites and pale blues")
{
    const Planet planet = planetOf(PlanetKind::Ice);
    for (const PlanetSurface* surface : {&planet.land, &planet.sea}) {
        for (const Rgb& colour : surface->colours) {
            REQUIRE(colour.blue >= colour.red);
            REQUIRE(colour.blue >= colour.green - 1e-4f);
        }
    }
}

TEST_CASE("an icy planet has darker cracks")
{
    const Planet planet = planetOf(PlanetKind::Ice);
    const PlanetRecipe recipe = recipeFor(PlanetKind::Ice);
    int cracked = 0;
    for (const Rgb& colour : planet.land.colours) {
        if (colour.red < 0.6f) {
            ++cracked;
        }
    }
    REQUIRE(cracked > 0);
    REQUIRE(recipe.crackColour.red < 0.6f);
}

TEST_CASE("a colour between two stops is a blend of them, and two stops at one height make an edge")
{
    const Rgb black{0.0f, 0.0f, 0.0f};
    const Rgb white{1.0f, 1.0f, 1.0f};
    const Rgb red{1.0f, 0.0f, 0.0f};
    const std::vector<ColourStop> stops{{0.0f, black}, {1.0f, white}, {1.0f, red}};

    REQUIRE(sameColour(colourAt(stops, -0.5f), black));
    REQUIRE(sameColour(colourAt(stops, 0.5f), Rgb{0.5f, 0.5f, 0.5f}));
    REQUIRE(sameColour(colourAt(stops, 0.999f), Rgb{0.999f, 0.999f, 0.999f}));
    REQUIRE(sameColour(colourAt(stops, 1.0f), red));
    REQUIRE(sameColour(colourAt(stops, 2.0f), red));
}
