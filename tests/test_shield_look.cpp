#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/shield_look.h"

using Catch::Matchers::WithinAbs;

namespace {
const Vec3 right{1.0f, 0.0f, 0.0f};
const Vec3 left{-1.0f, 0.0f, 0.0f};
const Vec3 up{0.0f, 1.0f, 0.0f};
} // namespace

TEST_CASE("charged and untouched, the shield is barely there, the same all round")
{
    const Shield shield;
    REQUIRE(shieldOpacityAt(shield, right) == shield_look::restingOpacity);
    REQUIRE(shieldOpacityAt(shield, up) == shield_look::restingOpacity);
    REQUIRE(shield_look::restingOpacity < 0.1f);
}

TEST_CASE("at a knock the shield flares up, strongest where it was struck, and fades")
{
    Shield shield;
    shield.hit(right);
    REQUIRE_THAT(shieldOpacityAt(shield, right), WithinAbs(shield_look::flashOpacity, 1e-5));
    REQUIRE(shieldOpacityAt(shield, up) < shieldOpacityAt(shield, right));
    REQUIRE(shieldOpacityAt(shield, left) < shieldOpacityAt(shield, up));
    REQUIRE(shieldOpacityAt(shield, left) > 0.0f); // a veil all round

    const float atOnce = shieldOpacityAt(shield, right);
    shield.update(shield::flashSeconds / 2.0f, Difficulty::Normal);
    REQUIRE(shieldOpacityAt(shield, right) < atOnce);
    REQUIRE(shieldOpacityAt(shield, right) > 0.0f);
}

TEST_CASE("once the flare is over the spent shield is not there until it is charged")
{
    Shield shield;
    shield.hit(right);
    shield.update(shield::flashSeconds, Difficulty::Normal);
    REQUIRE(shieldOpacityAt(shield, right) == 0.0f);
    shield.update(10.0f, Difficulty::Normal);
    REQUIRE(shieldOpacityAt(shield, right) == shield_look::restingOpacity);
}

TEST_CASE("from outside, the bubble is clear in its middle and brightens towards its rim")
{
    Shield shield;
    const Vec3 ahead{0.0f, 0.0f, -1.0f};
    for (int knocked = 0; knocked < 2; ++knocked) {
        const float middle = shieldSeenAt(shield, ahead, ahead);
        const float halfway = shieldSeenAt(shield, normalized(ahead + right), ahead);
        const float rim = shieldSeenAt(shield, right, ahead);
        REQUIRE(middle < halfway);
        REQUIRE(halfway < rim);
        REQUIRE(rim == shieldOpacityAt(shield, right));
        shield.hit(right);
    }
    REQUIRE(shieldSeenAt(Shield{}, ahead, ahead) < 0.005f); // nothing in the way of the view
}
