#pragma once

#include "vec3.h"

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

// The rings of the tutorial (Federico's decision, NDS-METEOR-67): a second
// kind of buoy, a thin wireframe doughnut to fly through. Yellow until the
// ship has passed through it, then green, like the buoys (src/game/buoy).
// The player reads them as "indicatori" too.
// Plain C++: no raylib here, so it can be tested without a window.

namespace ring_gate {
// From the centre to the middle of the tube, and the tube's own radius, in
// the scene's units: wide enough for the ship to pass through with room.
constexpr float radius = 4.0f;
constexpr float tubeRadius = 0.25f;
// The wireframe: lines running round the ring, and small circles round the
// tube every few steps along it.
constexpr int segmentsAround = 48;   // along the ring
constexpr int segmentsAcrossTube = 6; // round the tube
constexpr int tubeCircleEvery = 4;    // one circle round the tube every 4 steps
} // namespace ring_gate

struct RingGate {
    Vec3 centre{};
    Vec3 normal{0.0f, 0.0f, -1.0f}; // the way through it; length 1
    bool passed = false;
};

// The wireframe of the ring: line segments, each as its two ends in the scene.
std::vector<std::pair<Vec3, Vec3>> ringGateEdges(const RingGate& gate);

// Whether a ship going from `from` to `to` in one step passes through the
// ring: the step crosses the ring's plane inside its hole, either way.
bool passesThrough(Vec3 from, Vec3 to, const RingGate& gate);

// A course of rings flown through in order: only the next one counts, and
// the later ones are not shown yet.
class RingCourse {
public:
    RingCourse() = default;
    explicit RingCourse(std::vector<RingGate> gates);

    // The ship went from `from` to `to`: says whether it passed through the
    // ring whose turn it is (which then turns green, and the next one shows).
    bool update(Vec3 from, Vec3 to);

    // The rings shown: those passed and the one whose turn it is.
    std::vector<RingGate> shown() const;
    // The ring whose turn it is, if any is left.
    std::optional<RingGate> next() const;
    int passedCount() const;
    int size() const;

    // All yellow again, the first one next.
    void reset();

private:
    std::vector<RingGate> gates_;
    std::size_t next_ = 0;
};
