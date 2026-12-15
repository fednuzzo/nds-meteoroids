#pragma once

#include <random>

// How a star twinkles: its light falls and rises again gently, over and
// over, each star with its own rhythm. Plain C++: no raylib here, so it can
// be tested without a window.

struct Twinkle {
    float phase = 0.0f;  // where in its rhythm the star starts: 0 to 1
    float period = 3.0f; // seconds for its light to fall and rise again
};

// The light never falls below this share of a star's own brightness: it
// breathes clearly, yet smoothly, never a blink.
constexpr float dimmestTwinkle = 0.35f;

constexpr float shortestTwinklePeriod = 1.5f;
constexpr float longestTwinklePeriod = 4.0f;

// How much of its light a star shows `seconds` into its rhythm, from
// dimmestTwinkle to 1. At the start of its rhythm (phase 0) it shines fully;
// half a period later it is at its dimmest.
float twinkleLight(const Twinkle& twinkle, float seconds);

// A rhythm drawn at random: any phase, a period between the shortest and the
// longest. The same generator state always gives the same rhythm.
Twinkle randomTwinkle(std::mt19937& random);
