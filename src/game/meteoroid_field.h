#pragma once

#include "bounds_sphere.h"
#include "difficulty.h"
#include "lasers.h"
#include "meteoroid.h"

#include <optional>
#include <random>
#include <vector>

// The meteoroids in flight (Federico's decision): they are born far outside
// the boundary sphere and fly straight through it, never just grazing it,
// and whatever comes out the other side has got past. They do not come back
// in from the opposite side: the player's aim is to let as few past as
// possible. Far away they fade in as they come and fade out as they go, so
// none pops out of nothing. Everything follows the scene's time.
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
// The stretch of a path inside the sphere (its chord) is never shorter than
// this many times the radius.
constexpr float shortestChordInRadii = 1.0f;
// How far from the centre a meteoroid is born, and vanishes: well beyond
// the sphere and the lasers' reach, among the planets' orbits.
constexpr float farDistance = 240.0f;
// Over this much of the way in from farDistance it fades from nothing to
// solid, and over the same on the way out from solid to nothing.
constexpr float fadeDistance = 60.0f;
} // namespace meteoroid_field

// How fast a meteoroid of `size` flies, in units per second of scene time:
// the smaller, the faster, from 8 for a large one to 20 for a tiny one.
float speedOf(MeteoroidSize size);

// How solid a meteoroid is at `distance` from the centre: nothing at
// farDistance, fully solid from fadeDistance nearer in, smoothly between.
float visibilityAt(float distance);

class MeteoroidField {
public:
    explicit MeteoroidField(unsigned int seed = 4900);

    // Moves everything on for `seconds` of the scene's time: a new large
    // meteoroid as often as `difficulty` says while there is room, some of
    // them aimed at the `ship` if it is there, every meteoroid
    // along its path and turning, those that touch bouncing off each other
    // (src/game/meteoroid_bounce), fading in or out; those once in the
    // sphere and then out of it counted as past, and those faded away
    // taken away.
    void update(float seconds, const BoundsSphere& bounds,
        Difficulty difficulty = Difficulty::Easy, std::optional<Vec3> ship = std::nullopt);

    // The lasers against the meteoroids, after both have moved: every laser
    // whose sweep this frame touches a meteoroid vanishes (it stops at the
    // first one on its way), and every meteoroid hit is destroyed, giving
    // way to its pieces at `difficulty` (src/game/meteoroid_hits). Says how
    // many meteoroids were hit.
    int hitWith(Lasers& lasers, Difficulty difficulty);

    // A large meteoroid born now, far outside `bounds`, on a path through it.
    void spawn(const BoundsSphere& bounds);
    // A large meteoroid born now, as far out, heading straight for `target`.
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
    std::mt19937 random_;
    std::vector<Meteoroid> meteoroids_;
    static constexpr float longAgo = 1000.0f;
    float sinceSpawn_ = longAgo; // so the first comes at once
    int nextId_ = 1;
    int passed_ = 0;
    int destroyed_ = 0;
};
