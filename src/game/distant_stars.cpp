#include "distant_stars.h"

#include <cmath>
#include <random>

namespace {

constexpr float pi = 3.14159265f;
// The golden angle: turning by it each time spreads points evenly round a
// circle without ever lining them up.
constexpr float goldenAngle = 2.39996323f;

constexpr float faintest = 0.3f;
constexpr float brightest = 1.0f;

// An even layout on a sphere of radius 1: the Fibonacci spiral. Point `i` of
// `count` climbs evenly from the bottom to the top while turning by the
// golden angle each time.
Vec3 evenDirection(int i, int count)
{
    const float y = 1.0f - 2.0f * (static_cast<float>(i) + 0.5f) / static_cast<float>(count);
    const float ringRadius = std::sqrt(1.0f - y * y);
    const float angle = goldenAngle * static_cast<float>(i);
    return {ringRadius * std::cos(angle), y, ringRadius * std::sin(angle)};
}

} // namespace

std::vector<DistantStar> makeDistantStars(Vec3 centre, float radius, int count, unsigned int seed)
{
    std::mt19937 random(seed);

    // Each star gets about 4 pi / count of the sphere's surface; its side is
    // the usual gap between two neighbours. A nudge of up to half of it
    // breaks the pattern without opening holes or making clumps.
    const float spacing = std::sqrt(4.0f * pi / static_cast<float>(count));
    std::uniform_real_distribution<float> nudge(-0.5f * spacing, 0.5f * spacing);
    std::uniform_real_distribution<float> brightness(faintest, brightest);

    std::vector<DistantStar> stars;
    stars.reserve(static_cast<std::size_t>(count));

    for (int i = 0; i < count; ++i) {
        const Vec3 even = evenDirection(i, count);
        const Vec3 nudged{even.x + nudge(random), even.y + nudge(random), even.z + nudge(random)};

        DistantStar star{};
        star.position = centre + normalized(nudged) * radius;
        star.brightness = brightness(random);
        stars.push_back(star);
    }

    // Rhythms and colours are drawn only after every place and brightness,
    // so adding them did not move any star.
    for (DistantStar& star : stars) {
        star.twinkle = randomTwinkle(random);
        star.tint = randomStarTint(random);
    }
    return stars;
}
