#pragma once

#include "sun_light.h"
#include "vec3.h"

#include <array>
#include <optional>
#include <utility>
#include <vector>

// The buoys of the tutorial (Federico's decisions, NDS-METEOR-67): small
// markers the player finds by looking at them. The player reads them as
// "indicatori"; "buoys" is their name in the code.
// They look like part of the ship's interface: a wireframe octahedron, two
// pyramids joined at their base, glowing and slowly turning on itself,
// yellow until it is found, then green.
// Plain C++: no raylib here, so it can be tested without a window.

namespace buoy {
// From the middle to each of the six corners, in the scene's units: well in
// sight from 30 units away.
constexpr float size = 1.5f;
// How fast it turns on itself, round the scene's vertical.
constexpr float spinDegreesPerSecond = 45.0f;
// How long the reticle has to stay on it, in seconds of the scene's time,
// before it counts as found: a stray sweep of the mouse does not.
constexpr float spotSeconds = 1.0f;
// Its colours: yellow while it waits, green once found.
constexpr Rgb waiting{1.0f, 0.85f, 0.15f};
constexpr Rgb found{0.25f, 0.9f, 0.35f};
} // namespace buoy

struct Buoy {
    Vec3 position{};
    float spin = 0.0f;         // how far it has turned on itself, in radians
    float aimedSeconds = 0.0f; // how long the reticle has been on it so far
    bool spotted = false;      // found: it stays green from now on
};

// The line the reticle stands for: from the eye through the point the guns
// aim at.
struct Sightline {
    Vec3 eye{};
    Vec3 through{};
};

// The twelve edges of the buoy's octahedron, each as its two ends in the
// scene, turned as far as the buoy has turned.
std::array<std::pair<Vec3, Vec3>, 12> buoyEdges(const Buoy& buoy);

// Whether the reticle is on the buoy: the half-line from the eye through
// the aimed point passes within the buoy's size, ahead of the eye.
bool isAimedAt(const Sightline& sight, const Buoy& buoy);

// How far it has gone from yellow to green: 0 waiting, rising while the
// reticle stays on it, 1 once found.
float buoyGreenness(const Buoy& buoy);
Rgb buoyColour(const Buoy& buoy);

// A set of buoys, all following the scene's time.
class Buoys {
public:
    Buoys() = default;
    // Buoys waiting at `positions`.
    explicit Buoys(const std::vector<Vec3>& positions);

    // Turns them all for `seconds`, and moves on the one the reticle is on,
    // if any (the nearest one not found yet, when several are in line). It
    // is found after buoy::spotSeconds; one the reticle has left before
    // then starts again from yellow. Without a sightline (no ship), none
    // is looked at. Says how many were found in this step.
    int update(float seconds, std::optional<Sightline> sight);

    // All back to yellow, where they were.
    void reset();

    const std::vector<Buoy>& buoys() const;
    int spottedCount() const;
    // Where the buoys not found yet are: each is a target the player is
    // pointed to (src/game/target_marker), in yellow.
    std::vector<Vec3> waitingPositions() const;

private:
    std::vector<Buoy> buoys_;
};
