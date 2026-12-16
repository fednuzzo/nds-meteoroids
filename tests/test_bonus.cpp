#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/bonus.h"
#include "game/shield_look.h"

#include <numbers>

using Catch::Matchers::WithinAbs;

TEST_CASE("the shield recharge is in the shield's light blue")
{
    const Rgb colour = bonusColour(BonusKind::ShieldRecharge);
    REQUIRE(colour.red == shield_look::colour.red);
    REQUIRE(colour.green == shield_look::colour.green);
    REQUIRE(colour.blue == shield_look::colour.blue);
}

TEST_CASE("a bonus is a coin with its symbol inside, all round its place")
{
    const Bonus item{BonusKind::ShieldRecharge, {5.0f, 0.0f, -10.0f}};
    const auto edges = bonusEdges(item);
    // The two circles of the coin, the rim's joins and the shield.
    REQUIRE(edges.size() > 2 * bonus::segments + bonus::segments / bonus::rimEvery);
    int onRim = 0;
    int inside = 0;
    for (const auto& [from, to] : edges) {
        for (const Vec3 end : {from, to}) {
            const Vec3 local = end - item.position;
            const float across = std::hypot(local.x, local.y);
            REQUIRE(across <= bonus::radius + 1e-4f);
            REQUIRE(std::fabs(local.z) <= 0.5f * bonus::thickness + 1e-4f);
            if (std::fabs(across - bonus::radius) < 1e-3f) {
                ++onRim;
            } else {
                ++inside;
            }
        }
    }
    REQUIRE(onRim > 0);
    REQUIRE(inside > 0); // the shield in the middle
}

TEST_CASE("a bonus spins on itself round the vertical")
{
    Bonuses bonuses;
    bonuses.add(Bonus{BonusKind::ShieldRecharge, {0.0f, 0.0f, -10.0f}});
    bonuses.update(1.0f, std::nullopt);
    REQUIRE_THAT(bonuses.items().front().spin,
        WithinAbs(bonus::spinDegreesPerSecond * std::numbers::pi_v<float> / 180.0f, 1e-4));

    Bonus turned = bonuses.items().front();
    Bonus still = turned;
    still.spin = 0.0f;
    const auto [from, to] = bonusEdges(still).front();
    const auto [turnedFrom, turnedTo] = bonusEdges(turned).front();
    REQUIRE_THAT(turnedFrom.y, WithinAbs(from.y, 1e-5));
    REQUIRE_FALSE(std::fabs(turnedFrom.x - from.x) < 1e-3f);
}

TEST_CASE("the ship takes a bonus by flying into it, and it is gone")
{
    Bonuses bonuses;
    bonuses.add(Bonus{BonusKind::ShieldRecharge, {0.0f, 0.0f, -10.0f}});
    // From afar, nothing.
    REQUIRE(bonuses.update(0.1f, Vec3{0.0f, 0.0f, 0.0f}).empty());
    REQUIRE(bonuses.items().size() == 1);
    // Without the ship, nothing either.
    REQUIRE(bonuses.update(0.1f, std::nullopt).empty());
    // Touching it: taken once, then gone.
    const auto taken = bonuses.update(0.1f, Vec3{0.0f, 0.0f, -10.0f + bonus::takeDistance - 0.1f});
    REQUIRE(taken.size() == 1);
    REQUIRE(taken.front().kind == BonusKind::ShieldRecharge);
    REQUIRE(bonuses.items().empty());
    REQUIRE(bonuses.update(0.1f, Vec3{0.0f, 0.0f, -10.0f}).empty());
}
