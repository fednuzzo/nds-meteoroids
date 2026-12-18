#include "wind.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

// From `offset` to the copy of it nearest to zero, in a world that repeats
// itself every two `reach`es.
float nearestCopy(float offset, float reach)
{
    const float side = 2.0f * reach;
    return offset - side * std::floor(offset / side + 0.5f);
}

// How visible a mote is for where it is: not too near the eye, and gone
// before it leaves the cube.
float visibleAt(float distance)
{
    using namespace wind;
    const float fromNear = std::clamp((distance - nearest) / (nearClear - nearest), 0.0f, 1.0f);
    const float fadeStart = farFadeFrom * reach;
    const float fromFar = std::clamp((reach - distance) / (reach - fadeStart), 0.0f, 1.0f);
    return fromNear * fromFar;
}

} // namespace

std::vector<Vec3> makeWindMotes(int count, float reach, unsigned int seed)
{
    std::mt19937 random(seed);
    std::uniform_real_distribution<float> along(-reach, reach);
    std::vector<Vec3> motes;
    motes.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        Vec3 mote;
        mote.x = along(random);
        mote.y = along(random);
        mote.z = along(random);
        motes.push_back(mote);
    }
    return motes;
}

std::vector<WindStreak> windStreaks(const std::vector<Vec3>& motes, Vec3 eye, Vec3 velocity)
{
    std::vector<WindStreak> streaks;
    const float speed = std::min(length(velocity) / ShipMotion::topSpeed, 1.0f);
    if (speed <= 0.0f) {
        return streaks;
    }
    // The dust seems to move against the ship, so it comes from ahead.
    const Vec3 trail = velocity * wind::trailSeconds;
    for (const Vec3& mote : motes) {
        const Vec3 offset{nearestCopy(mote.x - eye.x, wind::reach),
            nearestCopy(mote.y - eye.y, wind::reach), nearestCopy(mote.z - eye.z, wind::reach)};
        const float opacity = wind::strongest * speed * visibleAt(length(offset));
        if (opacity > 0.0f) {
            const Vec3 head = eye + offset;
            streaks.push_back({head, head + trail, opacity});
        }
    }
    return streaks;
}
