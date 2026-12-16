#pragma once

#include "sun_light.h"
#include "vec3.h"

#include <optional>
#include <utility>
#include <vector>

// The bonuses (Federico's decision, NDS-METEOR-85): a wireframe coin that
// spins on itself, with a 3D symbol in its middle that says which bonus it
// is, in the colour of its kind. The ship takes one by flying into it;
// shooting it does nothing. Taken, it is gone. The first kind recharges the
// shield at once.
// Plain C++: no raylib here, so it can be tested without a window.

enum class BonusKind {
    ShieldRecharge, // a shield in the middle: recharges the shield at once
};

namespace bonus {
// The coin: its radius and its thickness, in the scene's units, a little
// larger than a buoy.
constexpr float radius = 2.0f;
constexpr float thickness = 0.4f;
// How many straight steps make each of its circles, and how often the rim
// joins them.
constexpr int segments = 40;
constexpr int rimEvery = 4;
// The symbol in its middle: as tall as this share of the coin's diameter,
// and this thick.
constexpr float symbolShare = 0.55f;
constexpr float symbolThickness = 0.35f;
// How fast it spins on itself, round the scene's vertical.
constexpr float spinDegreesPerSecond = 90.0f;
// The ship takes it when its middle comes this near: the coin and the
// ship's shield touching.
constexpr float takeDistance = radius + 2.5f;
} // namespace bonus

// The colour of a kind of bonus: the shield's light blue for the recharge.
Rgb bonusColour(BonusKind kind);

struct Bonus {
    BonusKind kind = BonusKind::ShieldRecharge;
    Vec3 position{};
    float spin = 0.0f; // how far it has turned on itself, in radians
};

// The wireframe of the bonus: the coin (its two circles joined round the
// rim) and its symbol in the middle (for the recharge, a shield with some
// thickness), each line as its two ends in the scene, turned as far as it
// has turned.
std::vector<std::pair<Vec3, Vec3>> bonusEdges(const Bonus& bonus);

// Whether a ship at `ship` takes the bonus.
bool takes(Vec3 ship, const Bonus& bonus);

// The bonuses there are, all following the scene's time.
class Bonuses {
public:
    // Turns them all for `seconds`; those the ship at `ship` touches, if it
    // is there, are taken and gone. Says which were taken.
    std::vector<Bonus> update(float seconds, std::optional<Vec3> ship);

    void add(Bonus bonus);
    void clear();
    const std::vector<Bonus>& items() const;

private:
    std::vector<Bonus> items_;
};
