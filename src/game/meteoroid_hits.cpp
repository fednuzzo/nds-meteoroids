#include "meteoroid_hits.h"

#include "meteoroid_field.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

namespace {

Vec3 randomDirection(std::mt19937& random)
{
    std::normal_distribution<float> gauss(0.0f, 1.0f);
    for (;;) {
        const Vec3 v{gauss(random), gauss(random), gauss(random)};
        if (length(v) > 1e-3f) {
            return normalized(v);
        }
    }
}

// Any direction at right angles to `direction` (of length 1).
Vec3 sideways(Vec3 direction, std::mt19937& random)
{
    for (;;) {
        const Vec3 side = cross(direction, randomDirection(random));
        if (length(side) > 1e-3f) {
            return normalized(side);
        }
    }
}

MeteoroidSize nextSizeDown(MeteoroidSize size)
{
    return static_cast<MeteoroidSize>(static_cast<int>(size) + 1);
}

} // namespace

float distanceToSegment(Vec3 point, Vec3 from, Vec3 to)
{
    const Vec3 along = to - from;
    const float lengthSquared = dot(along, along);
    if (lengthSquared <= 0.0f) {
        return length(point - from);
    }
    const float t = std::clamp(dot(point - from, along) / lengthSquared, 0.0f, 1.0f);
    return length(point - (from + along * t));
}

bool laserHits(Vec3 from, Vec3 to, const Meteoroid& meteoroid)
{
    return distanceToSegment(meteoroid.position, from, to) <= radiusOf(meteoroid.size);
}

bool breaksApart(MeteoroidSize size, Difficulty difficulty)
{
    // The hard ones always do. Then, from large on, a level that splits n
    // times breaks n sizes and lets the next one vanish.
    return static_cast<int>(size) - static_cast<int>(MeteoroidSize::Large) < splitsOf(difficulty);
}

std::vector<Meteoroid> splitOf(const Meteoroid& meteoroid, Difficulty difficulty, unsigned int seed)
{
    if (!breaksApart(meteoroid.size, difficulty)) {
        return {};
    }
    using namespace meteoroid_split;
    std::mt19937 random(seed);
    std::uniform_real_distribution<float> jitter(-1.0f, 1.0f);

    const MeteoroidSize size = nextSizeDown(meteoroid.size);
    const Vec3 heading = length(meteoroid.velocity) > 1e-6f
        ? normalized(meteoroid.velocity)
        : Vec3{0.0f, 0.0f, -1.0f};
    const Vec3 side = sideways(heading, random);

    std::vector<Meteoroid> pieces;
    for (const float sign : {1.0f, -1.0f}) {
        const float degrees = spreadDegrees + spreadJitterDegrees * jitter(random);
        const float angle = degrees * std::numbers::pi_v<float> / 180.0f;
        const Vec3 direction = heading * std::cos(angle) + side * (sign * std::sin(angle));
        const Vec3 start = meteoroid.position + side * (sign * startApartInRadii * radiusOf(size));

        Meteoroid piece = makeMeteoroid(0, size, static_cast<unsigned int>(random()), start);
        piece.slow = meteoroid.slow;
        piece.velocity = direction * paceOf(piece);
        piece.visibility = meteoroid.visibility;
        piece.entered = meteoroid.entered;
        piece.gotPast = meteoroid.gotPast;
        pieces.push_back(piece);
    }
    return pieces;
}

int hitsToClear(MeteoroidSize size, Difficulty difficulty)
{
    if (!breaksApart(size, difficulty)) {
        return 1;
    }
    return 1 + 2 * hitsToClear(nextSizeDown(size), difficulty);
}
