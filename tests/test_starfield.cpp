#include <catch2/catch_test_macros.hpp>

#include "game/starfield.h"

#include <cmath>

namespace {

bool isInView(const Star& star)
{
    return star.depth >= Starfield::nearDepth
        && star.depth <= Starfield::farDepth
        && std::abs(star.x) <= star.depth
        && std::abs(star.y) <= star.depth;
}

} // namespace

TEST_CASE("a new starfield has the stars it was asked for, all in view")
{
    Starfield starfield(200, 7);

    REQUIRE(starfield.stars().size() == 200);
    for (const Star& star : starfield.stars()) {
        REQUIRE(isInView(star));
    }
}

TEST_CASE("the same seed gives the same stars")
{
    Starfield first(50, 42);
    Starfield second(50, 42);

    for (int frame = 0; frame < 100; ++frame) {
        first.update(1.0f / 60.0f);
        second.update(1.0f / 60.0f);
    }

    for (std::size_t i = 0; i < first.stars().size(); ++i) {
        REQUIRE(first.stars()[i].x == second.stars()[i].x);
        REQUIRE(first.stars()[i].y == second.stars()[i].y);
        REQUIRE(first.stars()[i].depth == second.stars()[i].depth);
    }
}

TEST_CASE("stars come closer as time passes")
{
    Starfield starfield(1, 3);
    const Star before = starfield.stars()[0];

    // A short step, too short to reach the viewer or leave the view.
    starfield.update(0.001f);
    const Star after = starfield.stars()[0];

    REQUIRE(after.depth < before.depth);
}

TEST_CASE("after a long flight every star is still in view")
{
    Starfield starfield(300, 11);

    // Two minutes at 60 frames per second: every star is born again many times.
    for (int frame = 0; frame < 60 * 120; ++frame) {
        starfield.update(1.0f / 60.0f);
        for (const Star& star : starfield.stars()) {
            REQUIRE(isInView(star));
        }
    }
}

TEST_CASE("near stars look brighter than far stars")
{
    const Star far{0.0f, 0.0f, Starfield::farDepth, {}, {}};
    const Star near{0.0f, 0.0f, Starfield::nearDepth, {}, {}};

    REQUIRE(Starfield::inView(far).brightness < Starfield::inView(near).brightness);
    REQUIRE(Starfield::inView(near).brightness == 1.0f);
    REQUIRE(Starfield::inView(far).brightness == 0.0f);
}

TEST_CASE("a star drifts away from the centre as it comes closer")
{
    const Star far{0.2f, -0.1f, 1.0f, {}, {}};
    const Star near{0.2f, -0.1f, 0.5f, {}, {}};

    REQUIRE(Starfield::inView(near).x == 2.0f * Starfield::inView(far).x);
    REQUIRE(Starfield::inView(near).y == 2.0f * Starfield::inView(far).y);
}

TEST_CASE("the starfield counts the seconds of flight")
{
    Starfield starfield(10, 5);
    REQUIRE(starfield.elapsedSeconds() == 0.0f);

    starfield.update(0.5f);
    starfield.update(0.25f);

    REQUIRE(starfield.elapsedSeconds() == 0.75f);
}

TEST_CASE("every star of the title twinkles with a rhythm of its own")
{
    Starfield starfield(100, 9);

    bool phasesDiffer = false;
    const float firstPhase = starfield.stars()[0].twinkle.phase;
    for (const Star& star : starfield.stars()) {
        REQUIRE(star.twinkle.period >= shortestTwinklePeriod);
        REQUIRE(star.twinkle.period <= longestTwinklePeriod);
        if (star.twinkle.phase != firstPhase) {
            phasesDiffer = true;
        }
    }
    REQUIRE(phasesDiffer);
}

TEST_CASE("the title's stars have faint colours, mostly white")
{
    Starfield starfield(300, 13);

    int white = 0;
    for (const Star& star : starfield.stars()) {
        if (star.tint.red == 1.0f && star.tint.green == 1.0f && star.tint.blue == 1.0f) {
            ++white;
        }
    }
    REQUIRE(white > 100);
    REQUIRE(white < 300);
}
