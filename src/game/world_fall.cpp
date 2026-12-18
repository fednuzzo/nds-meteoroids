#include "world_fall.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

constexpr float fullTurn = 6.28318531f;

float smooth(float from, float to, float value)
{
    const float t = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Where a straight way from `from` meets the world, if it does.
bool meets(const WorldPlace& world, Vec3 from, Vec3 direction, Vec3& where)
{
    const Vec3 toCentre = world.centre - from;
    const float along = dot(toCentre, direction);
    const float offset = length(toCentre - direction * along);
    if (along <= 0.0f || offset >= world.radius) {
        return false;
    }
    where = from + direction * (along - std::sqrt(world.radius * world.radius - offset * offset));
    return true;
}

} // namespace

WorldFall startFall(Vec3 from, Vec3 velocity, const WorldPlace& world, unsigned int seed)
{
    WorldFall fall{from, velocity, {}, 0.0f};
    std::mt19937 random(seed);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const Vec3 down = normalized(world.centre - from);
    const Vec3 going = normalized(normalized(velocity) * (1.0f - world_fall::towardsMiddle)
        + down * world_fall::towardsMiddle);
    const Vec3 helper = std::abs(going.x) < 0.9f ? Vec3{1.0f, 0.0f, 0.0f} : Vec3{0.0f, 0.0f, 1.0f};
    const Vec3 hinge = rotated(normalized(cross(going, helper)), going, fullTurn * unit(random));
    const float turn = world_fall::scatterDegrees * fullTurn / 360.0f * std::sqrt(unit(random));
    const Vec3 direction = rotated(going, hinge, turn);
    if (meets(world, from, direction, fall.ground)) {
        return fall;
    }
    // It would miss: drawn in, on the side it was heading for.
    const Vec3 aside = direction - down * dot(direction, down);
    const Vec3 side = length(aside) > 1e-4f ? normalized(aside) : Vec3{};
    const Vec3 aim = world.centre + side * (world_fall::drawnInTo * world.radius);
    meets(world, from, normalized(aim - from), fall.ground);
    return fall;
}

// As it was going, plus a pull that grows with the square of the time, so
// that it ends exactly on the ground.
Vec3 fallPosition(const WorldFall& fall, float seconds)
{
    using world_fall::fallSeconds;
    const Vec3 pull = fall.ground - fall.from - fall.velocity * fallSeconds;
    const float t = seconds / fallSeconds;
    return fall.from + fall.velocity * seconds + pull * (t * t * t);
}

Vec3 fallVelocity(const WorldFall& fall, float seconds)
{
    using world_fall::fallSeconds;
    const Vec3 pull = fall.ground - fall.from - fall.velocity * fallSeconds;
    const float t = seconds / fallSeconds;
    return fall.velocity + pull * (3.0f * t * t / fallSeconds);
}

std::vector<FirePuff> fireTrail(const WorldFall& fall, float radius, unsigned int seed)
{
    using namespace world_fall;
    std::vector<FirePuff> puffs;
    const float caught = smooth(fireFrom, fireFull, fall.seconds);
    if (caught <= 0.0f) {
        return puffs;
    }
    for (int i = 0; i < trailPuffs; ++i) {
        const float back = static_cast<float>(i) / static_cast<float>(trailPuffs - 1);
        const float ago = trailSeconds * back;
        if (ago > fall.seconds) {
            break;
        }
        // Each puff flickers on its own.
        const float beat = static_cast<float>(seed % 97u) + 2.4f * static_cast<float>(i);
        const float flicker = 0.5f + 0.5f * std::sin(17.0f * fall.seconds + beat)
                * std::sin(11.0f * fall.seconds + 1.7f * beat);
        FirePuff puff;
        puff.at = fallPosition(fall, fall.seconds - ago);
        puff.size = radius * (4.6f - 3.0f * back) * (0.8f + 0.4f * flicker);
        puff.heat = 0.78f - 0.55f * back;
        puff.strength = caught * (1.0f - back) * (0.30f + 0.25f * flicker);
        puffs.push_back(puff);
    }
    return puffs;
}

float craterRadiusFor(float meteoroidRadius)
{
    using namespace world_fall;
    return smallestCrater + craterPerRadius * std::min(meteoroidRadius, largeRadius)
        + craterPerHardRadius * std::max(0.0f, meteoroidRadius - largeRadius);
}

std::vector<FirePuff> impactFire(const WorldImpact& impact)
{
    using namespace world_fall;
    std::vector<FirePuff> puffs;
    const float age = impact.seconds;
    const float wide = 2.0f * impact.craterRadius;
    if (age >= impactSeconds) {
        return puffs;
    }

    // The crater's floor, cooling down.
    const float left = 1.0f - age / emberSeconds;
    puffs.push_back({impact.at, 1.5f * wide, 0.25f + 0.25f * left, 0.75f * left * left});

    if (age < flashSeconds) {
        const float fading = 1.0f - age / flashSeconds;
        puffs.push_back({impact.at, wide * (6.0f + 8.0f * age / flashSeconds), 1.0f, fading * fading});
    }
    if (age < fireballSeconds) {
        const float life = age / fireballSeconds;
        const float size = wide * (1.8f + 3.0f * std::sqrt(life));
        const Vec3 risen = impact.up * (1.2f * wide * life);
        puffs.push_back({impact.at + risen, size, 0.85f - 0.55f * life, 0.9f * (1.0f - life)});
        puffs.push_back({impact.at + risen, 0.5f * size, 1.0f - 0.5f * life, 1.0f - life});
    }
    if (age < sparkSeconds) {
        // Thrown up in a crown, each at its own slant and speed, and pulled
        // back down.
        std::mt19937 random(impact.seed);
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        const Vec3 helper = std::abs(impact.up.x) < 0.9f ? Vec3{1.0f, 0.0f, 0.0f} : Vec3{0.0f, 0.0f, 1.0f};
        const Vec3 one = normalized(cross(impact.up, helper));
        const Vec3 other = cross(impact.up, one);
        for (int i = 0; i < sparks; ++i) {
            const float turn = fullTurn * (static_cast<float>(i) + 0.8f * unit(random))
                / static_cast<float>(sparks);
            const float farthest = wide * (1.2f + 2.8f * unit(random));
            const float highest = wide * (0.8f + 1.8f * unit(random));
            const float flight = sparkSeconds * (0.55f + 0.45f * unit(random));
            const float gone = age / flight;
            if (gone >= 1.0f) {
                continue; // back on the ground
            }
            const Vec3 outwards = one * std::cos(turn) + other * std::sin(turn);
            const Vec3 at = impact.at + outwards * (farthest * gone)
                + impact.up * (4.0f * highest * gone * (1.0f - gone));
            puffs.push_back({at, 0.34f * wide * (1.0f - 0.5f * gone), 0.9f - 0.6f * gone, 1.0f - gone * gone});
        }
    }
    return puffs;
}
