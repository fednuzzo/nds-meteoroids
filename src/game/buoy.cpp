#include "buoy.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {

constexpr float fullTurn = 2.0f * std::numbers::pi_v<float>;
constexpr float radiansPerDegree = std::numbers::pi_v<float> / 180.0f;

// The six corners of the octahedron round its middle, before it turns: the
// top and the bottom, then four round its waist.
constexpr std::array<Vec3, 6> corners = {{
    {0.0f, 1.0f, 0.0f},  // top
    {0.0f, -1.0f, 0.0f}, // bottom
    {1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f},
    {-1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, -1.0f},
}};

float mix(float from, float to, float share)
{
    return from + (to - from) * share;
}

} // namespace

std::array<std::pair<Vec3, Vec3>, 12> buoyEdges(const Buoy& buoy)
{
    std::array<Vec3, 6> at{};
    for (std::size_t i = 0; i < corners.size(); ++i) {
        at[i] = buoy.position + rotated(corners[i], {0.0f, 1.0f, 0.0f}, buoy.spin) * buoy::size;
    }

    std::array<std::pair<Vec3, Vec3>, 12> edges{};
    std::size_t next = 0;
    for (std::size_t w = 0; w < 4; ++w) {
        const Vec3 waist = at[2 + w];
        const Vec3 nextWaist = at[2 + (w + 1) % 4];
        edges[next++] = {at[0], waist};     // from the top
        edges[next++] = {at[1], waist};     // from the bottom
        edges[next++] = {waist, nextWaist}; // round the waist
    }
    return edges;
}

bool isAimedAt(const Sightline& sight, const Buoy& buoy)
{
    const Vec3 way = sight.through - sight.eye;
    if (length(way) <= 0.0f) {
        return false;
    }
    const Vec3 direction = normalized(way);
    const Vec3 toBuoy = buoy.position - sight.eye;
    const float ahead = dot(toBuoy, direction);
    if (ahead <= 0.0f) {
        return false; // behind the eye
    }
    const Vec3 nearest = sight.eye + direction * ahead;
    return length(buoy.position - nearest) <= buoy::size;
}

float buoyGreenness(const Buoy& buoy)
{
    if (buoy.spotted) {
        return 1.0f;
    }
    return std::clamp(buoy.aimedSeconds / buoy::spotSeconds, 0.0f, 1.0f);
}

Rgb buoyColour(const Buoy& buoy)
{
    const float share = buoyGreenness(buoy);
    return {mix(buoy::waiting.red, buoy::found.red, share),
        mix(buoy::waiting.green, buoy::found.green, share),
        mix(buoy::waiting.blue, buoy::found.blue, share)};
}

Buoys::Buoys(const std::vector<Vec3>& positions)
{
    for (const Vec3& position : positions) {
        Buoy buoy;
        buoy.position = position;
        buoys_.push_back(buoy);
    }
}

int Buoys::update(float seconds, std::optional<Sightline> sight)
{
    const float turn = buoy::spinDegreesPerSecond * radiansPerDegree * seconds;
    for (Buoy& buoy : buoys_) {
        buoy.spin = std::fmod(buoy.spin + turn, fullTurn);
    }

    // The buoy the reticle is on: the nearest one not found yet.
    Buoy* looked = nullptr;
    if (sight) {
        float nearest = 0.0f;
        for (Buoy& buoy : buoys_) {
            if (buoy.spotted || !isAimedAt(*sight, buoy)) {
                continue;
            }
            const float distance = length(buoy.position - sight->eye);
            if (looked == nullptr || distance < nearest) {
                looked = &buoy;
                nearest = distance;
            }
        }
    }

    int found = 0;
    for (Buoy& buoy : buoys_) {
        if (buoy.spotted) {
            continue;
        }
        if (&buoy != looked) {
            buoy.aimedSeconds = 0.0f; // the reticle left it: yellow again
            continue;
        }
        buoy.aimedSeconds += seconds;
        if (buoy.aimedSeconds >= buoy::spotSeconds) {
            buoy.aimedSeconds = buoy::spotSeconds;
            buoy.spotted = true;
            ++found;
        }
    }
    return found;
}

void Buoys::reset()
{
    for (Buoy& buoy : buoys_) {
        buoy.spin = 0.0f;
        buoy.aimedSeconds = 0.0f;
        buoy.spotted = false;
    }
}

const std::vector<Buoy>& Buoys::buoys() const
{
    return buoys_;
}

std::vector<Vec3> Buoys::waitingPositions() const
{
    std::vector<Vec3> positions;
    for (const Buoy& buoy : buoys_) {
        if (!buoy.spotted) {
            positions.push_back(buoy.position);
        }
    }
    return positions;
}

int Buoys::spottedCount() const
{
    return static_cast<int>(std::count_if(buoys_.begin(), buoys_.end(),
        [](const Buoy& buoy) { return buoy.spotted; }));
}
