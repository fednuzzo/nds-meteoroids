#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/shield.h"

using Catch::Matchers::WithinAbs;

namespace {

constexpr float frame = 1.0f / 60.0f;

// Seconds of scene time, frame by frame, until `shield` is charged again.
float secondsToCharge(Shield& shield, Difficulty difficulty)
{
    float seconds = 0.0f;
    while (!shield.charged() && seconds < 100.0f) {
        shield.update(frame, difficulty);
        seconds += frame;
    }
    return seconds;
}

} // namespace

TEST_CASE("the shield starts fully charged, and a knock spends it")
{
    Shield shield;
    REQUIRE(shield.charged());
    REQUIRE(shield.charge() == 1.0f);

    shield.hit({1.0f, 0.0f, 0.0f});
    REQUIRE_FALSE(shield.charged());
    REQUIRE(shield.charge() == 0.0f);
    REQUIRE(shield.secondsSinceHit() == 0.0f);
    REQUIRE(shield.hitDirection() == Vec3{1.0f, 0.0f, 0.0f});
}

TEST_CASE("the shield charges again in 5, 10, 15 or 30 seconds, as the level says")
{
    const struct {
        Difficulty difficulty;
        float seconds;
    } levels[] = {
        {Difficulty::Easy, 5.0f},
        {Difficulty::Normal, 10.0f},
        {Difficulty::Hard, 15.0f},
        {Difficulty::Extreme, 30.0f},
    };
    for (const auto& level : levels) {
        Shield shield;
        shield.hit({0.0f, 0.0f, -1.0f});
        REQUIRE_THAT(secondsToCharge(shield, level.difficulty), WithinAbs(level.seconds, 2.0f * frame));
    }
}

TEST_CASE("the shield guards only when fully charged")
{
    Shield shield;
    shield.hit({0.0f, 0.0f, -1.0f});
    shield.update(9.9f, Difficulty::Normal);
    REQUIRE_THAT(shield.charge(), WithinAbs(0.99, 1e-4));
    REQUIRE_FALSE(shield.charged());
    shield.update(0.2f, Difficulty::Normal);
    REQUIRE(shield.charged());
    REQUIRE(shield.charge() == 1.0f); // never more than full
}

TEST_CASE("the shield follows the scene's time: stopped, it neither charges nor fades")
{
    Shield shield;
    shield.hit({0.0f, 0.0f, -1.0f});
    shield.update(0.0f, Difficulty::Easy);
    REQUIRE(shield.charge() == 0.0f);
    REQUIRE(shield.secondsSinceHit() == 0.0f);
    shield.update(0.5f, Difficulty::Easy);
    REQUIRE_THAT(shield.secondsSinceHit(), WithinAbs(0.5, 1e-5));
}

TEST_CASE("reset charges the shield fully and forgets the knock")
{
    Shield shield;
    shield.hit({0.0f, 1.0f, 0.0f});
    shield.reset();
    REQUIRE(shield.charged());
    REQUIRE(shield.secondsSinceHit() > shield::flashSeconds);
}

TEST_CASE("out of the defence sphere the shield holds its charge, and the glow still fades")
{
    Shield shield;
    shield.hit({0.0f, 1.0f, 0.0f});
    shield.update(2.0f, Difficulty::Easy, true); // 2 of 5 seconds inside
    REQUIRE_THAT(shield.charge(), WithinAbs(0.4, 1e-5));

    shield.update(10.0f, Difficulty::Easy, false);
    REQUIRE_THAT(shield.charge(), WithinAbs(0.4, 1e-5));
    REQUIRE(shield.secondsSinceHit() > shield::flashSeconds);

    // Back inside, it picks up where it was.
    shield.update(3.0f, Difficulty::Easy, true);
    REQUIRE(shield.charged());
}

TEST_CASE("a recharge fills the shield at once, glowing where it came from")
{
    Shield shield;
    shield.hit({0.0f, 0.0f, -1.0f});
    shield.update(1.0f, Difficulty::Extreme);
    REQUIRE_FALSE(shield.charged());
    shield.recharge({1.0f, 0.0f, 0.0f});
    REQUIRE(shield.charged());
    REQUIRE(shield.charge() == 1.0f);
    REQUIRE(shield.secondsSinceHit() == 0.0f);
    REQUIRE(shield.hitDirection() == Vec3{1.0f, 0.0f, 0.0f});
}
