#pragma once

#include "star_tint.h"
#include "twinkle.h"

#include <random>
#include <vector>

// A field of stars that slowly come towards the viewer, as if flying.
// Plain C++: no raylib here, so it can be tested without a window.
//
// Each star has a position (x, y) and a depth: 1 is far away, near 0 is
// close to the viewer. Seen from the viewer, a star appears at (x / depth,
// y / depth): as the depth shrinks, the star drifts away from the centre.
// The view spans -1 to 1 on both axes, so a star is in view while
// |x| <= depth and |y| <= depth.

struct Star {
    float x;
    float y;
    float depth;
    Twinkle twinkle; // its own rhythm of light, kept when it is born again
    StarTint tint;   // the faint colour of its light, kept too
};

// Where and how a star appears in the view.
struct StarInView {
    float x;          // -1 (left) to 1 (right)
    float y;          // -1 (top) to 1 (bottom)
    float brightness; // 0 (faint, far) to 1 (bright, near)
};

class Starfield {
public:
    static constexpr float farDepth = 1.0f;
    static constexpr float nearDepth = 0.05f;
    static constexpr float speed = 0.15f; // depth travelled per second

    // The seed makes the field repeatable: the same seed gives the same stars.
    Starfield(int starCount, unsigned int seed);

    // Moves every star closer by `seconds` of flight. A star that leaves the
    // view or comes too close is born again far away.
    void update(float seconds);

    const std::vector<Star>& stars() const;

    // All the seconds of flight so far: the clock of the stars' twinkle.
    float elapsedSeconds() const;

    static StarInView inView(const Star& star);

private:
    void placeFarAway(Star& star);
    float randomBetween(float low, float high);

    std::vector<Star> stars_;
    std::mt19937 random_;
    float elapsedSeconds_ = 0.0f;
};
