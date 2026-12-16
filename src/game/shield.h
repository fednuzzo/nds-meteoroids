#pragma once

#include "difficulty.h"
#include "vec3.h"

// The ship's shield (Federico's decision): a guard against knocks. It only
// guards while it is fully charged. A meteoroid that touches it then
// bounces off, and the shield is spent; it charges again with the scene's
// time, quicker at an easy level and slower at a hard one (5, 10, 15 or 30
// seconds), but only while the ship is inside the defence sphere: out of it
// the charge stays as it is (NDS-METEOR-62). Without it, a meteoroid
// reaches the ship (NDS-METEOR-53).
// Plain C++: no raylib here, so it can be tested without a window.

namespace shield {
constexpr float radius = 2.5f;       // round the ship's centre, a little larger than the ship
constexpr float flashSeconds = 0.4f; // how long it glows after a knock
} // namespace shield

class Shield {
public:
    // Whether it guards the ship: only when fully charged.
    bool charged() const;
    // How charged it is, from 0 (just spent) to 1 (full).
    float charge() const;

    // Charges it on for `seconds` of the scene's time, as fast as
    // `difficulty` says, if the ship is `insideDefence`; out of the defence
    // sphere the charge holds. The glow of a knock fades either way.
    void update(float seconds, Difficulty difficulty, bool insideDefence = true);

    // A meteoroid knocked it from `towards`, a direction from its centre of
    // length 1: it is spent, and it glows there for a moment.
    void hit(Vec3 towards);

    // How much of the scene's time has passed since the last knock, and
    // where it came from, for the glow. Long ago before any knock.
    float secondsSinceHit() const;
    Vec3 hitDirection() const;

    // Fully charged at once, by a bonus taken from `towards` (a direction
    // from its centre of length 1): it glows there for a moment.
    void recharge(Vec3 towards);
    // Fully charged again, with no knock to show.
    void reset();

private:
    static constexpr float longAgo = 1000.0f;

    float charge_ = 1.0f;
    float secondsSinceHit_ = longAgo;
    Vec3 hitDirection_{0.0f, 0.0f, -1.0f};
};
