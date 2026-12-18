#include "meteoroid_damage.h"

#include "noise.h"
#include "sun_fire.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

namespace {

constexpr std::array<int, meteoroidSizeCount> hitsBySize = {10, 4, 1, 1, 1, 1, 1};

float smooth(float from, float to, float value)
{
    const float t = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

} // namespace

int hitsToBreak(MeteoroidSize size)
{
    return hitsBySize[static_cast<std::size_t>(size)];
}

float damageOf(const Meteoroid& meteoroid)
{
    return static_cast<float>(meteoroid.strikes.size())
        / static_cast<float>(hitsToBreak(meteoroid.size));
}

bool takeHit(Meteoroid& meteoroid, int shot, Vec3 where)
{
    if (shot == meteoroid.lastShot) {
        return false;
    }
    meteoroid.lastShot = shot;
    const Vec3 outward = normalized(where - meteoroid.position);
    meteoroid.strikes.push_back({turnedToOwn(meteoroid.pose(), outward), 0.0f});
    return true;
}

Vec3 strikePoint(const Meteoroid& meteoroid, Vec3 from, Vec3 direction)
{
    const float radius = radiusOf(meteoroid.size);
    const Vec3 toCentre = meteoroid.position - from;
    const float along = dot(toCentre, direction);
    const Vec3 nearest = from + direction * along;
    const float offset = length(meteoroid.position - nearest);
    if (offset >= radius) {
        return nearest;
    }
    return nearest - direction * std::sqrt(radius * radius - offset * offset);
}

std::vector<float> cracksOf(const MeteoroidShape& shape, unsigned int seed)
{
    // Along the lines where a noise changes sign, which run and join like
    // cracks, bent by a finer one.
    const Noise lines(seed + 31u);
    // As wide as the rock's points can show: the fewer, the wider.
    const float wide = 0.085f * std::sqrt(10242.0f / static_cast<float>(shape.points.size()));
    std::vector<float> cracks;
    cracks.reserve(shape.points.size());
    for (const Vec3& point : shape.points) {
        const Vec3 direction = normalized(point);
        const float value = lines.fractal(direction * 2.4f, 4);
        cracks.push_back(smooth(wide, 0.2f * wide, std::abs(value)));
    }
    return cracks;
}

std::vector<Rgb> damageGlow(const MeteoroidShape& shape, const std::vector<float>& cracks,
    const Meteoroid& meteoroid)
{
    using namespace meteoroid_damage;
    std::vector<Rgb> glow(shape.points.size());
    if (meteoroid.strikes.empty()) {
        return glow;
    }
    const float damage = damageOf(meteoroid);
    const float reach = firstReach + moreReach * damage;
    for (std::size_t i = 0; i < shape.points.size(); ++i) {
        const Vec3 direction = normalized(shape.points[i]);
        float open = 0.0f;
        float flash = 0.0f;
        for (const MeteoroidStrike& strike : meteoroid.strikes) {
            const float away = length(direction - strike.at);
            open = std::max(open, smooth(reach, 0.3f * reach, away));
            if (strike.seconds < flashSeconds) {
                const float fading = 1.0f - strike.seconds / flashSeconds;
                flash = std::max(flash, fading * std::exp(-away * away / 0.05f));
            }
        }
        const float heat = std::max(cracks[i] * open * (0.5f + 0.35f * damage), 0.9f * flash);
        if (heat > 0.0f) {
            glow[i] = fireColour(heat);
        }
    }
    return glow;
}

std::vector<FirePuff> burstFire(const MeteoroidBurst& burst)
{
    using namespace meteoroid_damage;
    std::vector<FirePuff> puffs;
    const float life = burst.seconds / burstSeconds;
    if (life >= 1.0f) {
        return puffs;
    }
    const float left = 1.0f - life;
    puffs.push_back({burst.at, burst.radius * (3.0f + 5.0f * std::sqrt(life)), 0.9f - 0.6f * life,
        left * left});
    puffs.push_back({burst.at, burst.radius * (2.0f + 2.0f * life), 1.0f, left * left * left * left});

    // The splinters fly out all round, each at its own pace, and cool down.
    std::mt19937 random(burst.seed);
    std::normal_distribution<float> gauss(0.0f, 1.0f);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    for (int i = 0; i < splinters; ++i) {
        const Vec3 way = normalized({gauss(random), gauss(random), gauss(random)});
        const float farthest = burst.radius * (1.6f + 2.2f * unit(random));
        const float gone = 1.0f - left * left; // fast at first
        puffs.push_back({burst.at + way * (0.6f * burst.radius + farthest * gone),
            burst.radius * (0.12f + 0.16f * unit(random)), 0.95f - 0.6f * life, left});
    }
    return puffs;
}
