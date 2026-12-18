#pragma once

#include "bounds_sphere.h"
#include "difficulty.h"
#include "lasers.h"
#include "meteoroid.h"

#include <optional>
#include <random>
#include <vector>

// The meteoroids in flight (Federico's decision): they are born far outside
// the defence sphere and fly straight through it, never just grazing it,
// and whatever comes out the other side has got past. They do not come back
// in from the opposite side: the player's aim is to let as few past as
// possible. Far from the ship they fade in as they come and fade out as they
// go, so none pops out of nothing, wherever the ship flies in the exploration
// sphere. Everything follows the scene's time.
// The lasers break them apart (src/game/meteoroid_hits): the pieces fly on
// like the others, and those that come out of the sphere count as past too.
// Two that touch bounce off each other, whole.
// Plain C++: no raylib here, so it can be tested without a window.

namespace meteoroid_field {
// How often a large one is born and how many may fly at once go by the
// level of difficulty (meteoroidSpawnSecondsOf, mostLargeMeteoroidsOf).
// This share of those born head straight for the ship, wherever it is at
// that moment, so that standing still is not safe (Federico's decision).
constexpr float aimedShare = 0.15f;
// Out of the defence sphere the share grows with the ship's distance from
// it, up to this much at the edge of the exploration sphere: straying far
// from the defence is risky (NDS-METEOR-58).
constexpr float farAimedShare = 0.5f;
// No meteoroid is born nearer than this to the ship: none pops up beside it.
constexpr float clearOfShipAtBirth = 120.0f;
// How many places are tried for a birth clear of the ship.
constexpr int birthTries = 16;
// However the distance to the ship changes, a meteoroid's visibility never
// goes from nothing to solid, or back, in less than this many seconds.
constexpr float fadeSeconds = 2.0f;
// The stretch of a path inside the sphere (its chord) is never shorter than
// this many times the radius.
constexpr float shortestChordInRadii = 1.0f;
// How far from the centre a meteoroid is born, and vanishes: well beyond
// the sphere and the lasers' reach, among the planets' orbits.
constexpr float farDistance = 240.0f;
// Over this much of the way in from farDistance it fades from nothing to
// solid, and over the same on the way out from solid to nothing.
constexpr float fadeDistance = 60.0f;
// How fast a slow meteoroid of the tutorial flies, and its pieces, whatever
// their size (NDS-METEOR-84): slow enough to follow and to hit.
constexpr float slowSpeed = 3.0f;
// In a map of defence the meteoroids are born only on the side of the sky:
// this high over the level, in degrees, and round the front as a bell curve
// this wide: most of them ahead, some from the sides, a few from behind.
constexpr float lowestBirthDegrees = 5.0f;
constexpr float highestBirthDegrees = 60.0f;
constexpr float birthSpreadDegrees = 60.0f;
} // namespace meteoroid_field

// How fast a meteoroid of `size` flies, in units per second of scene time:
// the smaller, the faster, from 8 for a large one to 20 for a tiny one.
float speedOf(MeteoroidSize size);
// How fast `meteoroid` flies: slowSpeed if it is a slow one, else the
// speed of its size.
float paceOf(const Meteoroid& meteoroid);

// How solid a meteoroid is at `distance` from whoever looks (the ship, or
// the centre when there is none): nothing at farDistance, fully solid from
// fadeDistance nearer in, smoothly between.
float visibilityAt(float distance);

// The share of those born that head for the ship, when the ship is
// `shipDistance` from the centre: aimedShare inside the defence sphere of
// `defenceRadius`, growing evenly to farAimedShare at `explorationRadius`.
float aimedShareAt(float shipDistance, float defenceRadius, float explorationRadius);

class MeteoroidField {
public:
    explicit MeteoroidField(unsigned int seed = 4900);

    // From now on they are born only in the sky, over the level and mostly
    // ahead (towards -Z), as in a map with a world to defend below.
    void comeFromTheSky();

    // Moves everything on for `seconds` of the scene's time: a new large
    // meteoroid as often as `difficulty` says while there is room, some of
    // them aimed at the `ship` if it is there (more of them the farther it
    // is from `bounds`, up to the edge at `explorationRadius`), none born
    // near it; every meteoroid along its path and turning, those that touch
    // bouncing off each other (src/game/meteoroid_bounce), fading in or out
    // with the distance from the ship; those once in the sphere and then
    // out of it counted as past, and those faded away taken away.
    // While the ship is gone, where it was last stands in for it.
    // Without `spawning` none is born: those there are still move.
    void update(float seconds, const BoundsSphere& bounds,
        Difficulty difficulty = Difficulty::Easy, std::optional<Vec3> ship = std::nullopt,
        float explorationRadius = 0.0f, bool spawning = true);

    // The lasers against the meteoroids, after both have moved: every laser
    // whose sweep this frame touches a meteoroid vanishes (it stops at the
    // first one on its way), and every meteoroid hit is destroyed, giving
    // way to its pieces at `difficulty` (src/game/meteoroid_hits). Says the
    // size of each meteoroid hit, for the score.
    std::vector<MeteoroidSize> hitWith(Lasers& lasers, Difficulty difficulty);

    // A large meteoroid born now, far outside `bounds`, on a path through it,
    // and if it can be, not nearer than clearOfShipAtBirth to `awayFrom`.
    void spawn(const BoundsSphere& bounds, std::optional<Vec3> awayFrom = std::nullopt);
    // A large meteoroid born now, as far out, heading straight for `target`,
    // and if it can be, not nearer than clearOfShipAtBirth to it.
    void spawnAimedAt(const BoundsSphere& bounds, Vec3 target);
    // Puts `meteoroid` in flight just as it is, with a new id of its own.
    void add(Meteoroid meteoroid);

    // The first meteoroid that touches a sphere nothing can push, such as
    // the ship's shield or hull, moving at `sphereVelocity`, bounces off it
    // (src/game/meteoroid_bounce). Says where it struck, as a direction
    // from the sphere's centre; nothing if none touched.
    std::optional<Vec3> bounceOffSphere(Vec3 centre, float radius, Vec3 sphereVelocity = {});

    // Whether no meteoroid is within `radius` of `centre`, counting its own
    // size: room for the ship to come back.
    bool clearAround(Vec3 centre, float radius) const;

    const std::vector<Meteoroid>& meteoroids() const;
    // How many have got past so far.
    int passed() const;
    // How many the lasers have hit so far: each one hit is gone, whether it
    // broke into pieces or simply vanished.
    int destroyed() const;

    // Empty, with the counts back to zero; the next one is born at once.
    void clear();

private:
    // Where in the sky the next one comes from: a direction from the centre.
    Vec3 skyDirection();

    std::mt19937 random_;
    bool fromTheSky_ = false;
    std::vector<Meteoroid> meteoroids_;
    static constexpr float longAgo = 1000.0f;
    float sinceSpawn_ = longAgo; // so the first comes at once
    int nextId_ = 1;
    // Where the ship was last seen: it stands in for the ship while the
    // ship is gone. Nothing before the ship was ever seen.
    std::optional<Vec3> lastShip_;
    int passed_ = 0;
    int destroyed_ = 0;
};
