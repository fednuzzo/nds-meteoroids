#include "twinkle.h"

#include <cmath>

namespace {

constexpr float twoPi = 6.28318531f;

} // namespace

float twinkleLight(const Twinkle& twinkle, float seconds)
{
    // How far the star is into its current rhythm, 0 to 1. Keeping only the
    // fraction keeps the wave smooth however long the game runs.
    const float rhythms = twinkle.phase + seconds / twinkle.period;
    const float fraction = rhythms - std::floor(rhythms);

    // A cosine wave: 1 at the start of the rhythm, 0 halfway, 1 again at the
    // end, with no sudden jumps.
    const float wave = 0.5f + 0.5f * std::cos(twoPi * fraction);
    return dimmestTwinkle + (1.0f - dimmestTwinkle) * wave;
}

Twinkle randomTwinkle(std::mt19937& random)
{
    std::uniform_real_distribution<float> phase(0.0f, 1.0f);
    std::uniform_real_distribution<float> period(shortestTwinklePeriod, longestTwinklePeriod);

    Twinkle twinkle{};
    twinkle.phase = phase(random);
    twinkle.period = period(random);
    return twinkle;
}
