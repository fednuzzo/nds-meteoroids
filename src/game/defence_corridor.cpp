#include "defence_corridor.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float fullTurn = 6.28318531f;

// Two directions at right angles to the flow and to each other: the plane
// its rings lie in.
struct Across {
    Vec3 one;
    Vec3 other;
};

Across acrossOf(const DefenceCorridor& corridor)
{
    // Any direction well away from the flow will do to start from.
    const Vec3 helper =
        std::abs(corridor.flow.z) < 0.9f ? Vec3{0.0f, 0.0f, 1.0f} : Vec3{1.0f, 0.0f, 0.0f};
    const Vec3 one = normalized(cross(corridor.flow, helper));
    return {one, cross(corridor.flow, one)};
}

// A place at random on a disc of radius 1 across the corridor, all equally
// likely.
Vec3 onDisc(const Across& across, std::mt19937& random)
{
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const float out = std::sqrt(unit(random));
    const float turn = fullTurn * unit(random);
    return across.one * (out * std::cos(turn)) + across.other * (out * std::sin(turn));
}

} // namespace

float alongCorridor(const DefenceCorridor& corridor, Vec3 point)
{
    return dot(point - corridor.centre, corridor.flow);
}

float distanceFromCorridor(const DefenceCorridor& corridor, Vec3 point)
{
    const float along = alongCorridor(corridor, point);
    const Vec3 sideways = point - corridor.centre - corridor.flow * along;
    const float beyondEnds = std::max(0.0f, std::abs(along) - corridor.halfLength);
    const float beyondWall = std::max(0.0f, length(sideways) - corridor.radius);
    return std::hypot(beyondEnds, beyondWall);
}

bool insideCorridor(const DefenceCorridor& corridor, Vec3 point)
{
    return distanceFromCorridor(corridor, point) <= 0.0f;
}

bool pastCorridor(const DefenceCorridor& corridor, Vec3 position, Vec3 velocity, float size)
{
    return dot(velocity, corridor.flow) > 0.0f
        && alongCorridor(corridor, position) > corridor.halfLength + size;
}

CorridorPath pathDown(const DefenceCorridor& corridor, std::mt19937& random, float before, float size)
{
    using namespace defence_corridor;
    const Across across = acrossOf(corridor);
    const float widest =
        std::clamp(corridor.radius - size, 0.0f, widestPath * corridor.radius);
    const Vec3 middle = corridor.centre + onDisc(across, random) * widest;
    const Vec3 direction = normalized(corridor.flow + onDisc(across, random) * mostLean);
    return {middle - direction * before, direction};
}

std::vector<CorridorStretch> corridorStretches(const DefenceCorridor& corridor, float sceneSeconds)
{
    using namespace defence_corridor;
    const Across across = acrossOf(corridor);
    const Vec3 top = corridor.centre - corridor.flow * corridor.halfLength;
    const float wholeLength = 2.0f * corridor.halfLength;
    const float front = std::fmod(sceneSeconds * waveSpeed, waveSpacing);

    // How solid the lines are, this far down from the top.
    auto opacityAt = [front](float down) {
        const float behind = std::fmod(front - down + 100.0f * waveSpacing, waveSpacing);
        return restingOpacity + waveOpacity * std::exp(-behind / waveTail);
    };
    auto onWall = [&](float turn, float down) {
        return top + corridor.flow * down
            + (across.one * std::cos(turn) + across.other * std::sin(turn)) * corridor.radius;
    };

    std::vector<CorridorStretch> stretches;
    stretches.reserve(static_cast<std::size_t>(rings * stretchesPerRing + lines * stretchesPerLine));
    for (int ring = 0; ring < rings; ++ring) {
        const float down = wholeLength * static_cast<float>(ring) / static_cast<float>(rings - 1);
        const float step = fullTurn / static_cast<float>(stretchesPerRing);
        for (int i = 0; i < stretchesPerRing; ++i) {
            const float turn = step * static_cast<float>(i);
            stretches.push_back({onWall(turn, down), onWall(turn + step, down), opacityAt(down)});
        }
    }
    for (int line = 0; line < lines; ++line) {
        const float turn = fullTurn * static_cast<float>(line) / static_cast<float>(lines);
        const float step = wholeLength / static_cast<float>(stretchesPerLine);
        for (int i = 0; i < stretchesPerLine; ++i) {
            const float down = step * static_cast<float>(i);
            stretches.push_back(
                {onWall(turn, down), onWall(turn, down + step), opacityAt(down + 0.5f * step)});
        }
    }
    return stretches;
}

void CorridorSignal::update(bool coming, float seconds)
{
    const float change = seconds / defence_corridor::fadeSeconds;
    strength_ = std::clamp(strength_ + (coming ? change : -change), 0.0f, 1.0f);
}

float CorridorSignal::strength() const
{
    return strength_;
}

void CorridorSignal::reset()
{
    strength_ = 0.0f;
}
