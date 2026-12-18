#include "defended_world.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

constexpr float pi = 3.14159265f;
constexpr float degrees = pi / 180.0f;

float smooth(float from, float to, float value)
{
    const float t = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

Rgb blend(Rgb a, Rgb b, float t)
{
    return a * (1.0f - t) + b * t;
}

// The Moon's craters, one size after the other: space is cut into cells,
// each half as wide as the ones before, and each may hold one crater.
constexpr float largestCellKm = 480.0f;
constexpr int craterSizes = 8;          // down to cells of some 4 km
constexpr float craterChance = 0.55f;   // of a cell holding one
constexpr float seaCraterChance = 0.3f; // the same in the seas, for all but the largest
// A crater's radius, as a share of its cell; its rim fades out at
// rimReach times the radius, which must stay within half a cell.
constexpr float smallestInCell = 0.1f;
constexpr float largestInCell = 0.33f;
constexpr float rimReach = 1.5f;

// A number from 0 to 1 for a cell, always the same one, `which` telling
// apart the several numbers a cell needs.
float cellValue(int x, int y, int z, unsigned int seed, unsigned int which)
{
    std::uint32_t h = seed * 374761393u + which * 2246822519u;
    h ^= static_cast<std::uint32_t>(x) * 668265263u;
    h = (h << 13) | (h >> 19);
    h ^= static_cast<std::uint32_t>(y) * 3266489917u;
    h = (h << 13) | (h >> 19);
    h ^= static_cast<std::uint32_t>(z) * 2654435761u;
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    h *= 3266489917u;
    h ^= h >> 16;
    return static_cast<float>(h >> 8) / 16777216.0f;
}

} // namespace

float angularRadiusOf(const DefendedWorld& world)
{
    return std::asin(world.radiusKm / (world.radiusKm + world.altitudeKm));
}

WorldPlace placeOf(const DefendedWorld& world, Vec3 mapCentre)
{
    using namespace defended_world;
    WorldPlace place;
    place.radius = groundDistance * world.radiusKm / world.altitudeKm;
    const float below = std::min(horizonBelowDegrees * degrees + angularRadiusOf(world), pi / 2.0f);
    const Vec3 towards{0.0f, -std::sin(below), -std::cos(below)};
    place.centre = mapCentre + towards * (groundDistance + place.radius);
    return place;
}

float horizonDistance(const DefendedWorld& world)
{
    const float radius = defended_world::groundDistance * world.radiusKm / world.altitudeKm;
    const float fromCentre = radius + defended_world::groundDistance;
    return std::sqrt(fromCentre * fromCentre - radius * radius);
}

float craterDepthKm(float diameterKm)
{
    // As measured on the Moon: small ones are bowls, a fifth as deep as they
    // are wide; larger than some 11 km their walls slump and the floor rises.
    return diameterKm < 11.0f ? 0.196f * std::pow(diameterKm, 1.01f)
                              : 1.044f * std::pow(diameterKm, 0.301f);
}

MoonGround::MoonGround(float radiusKm, unsigned int seed)
    : radiusKm_(radiusKm)
    , seed_(seed)
    , seas_(seed)
    , relief_(seed + 1u)
{
}

float MoonGround::seaAt(Vec3 placeKm) const
{
    return smooth(0.06f, 0.16f, seas_.fractal(placeKm * (1.0f / 900.0f), 4));
}

Ground MoonGround::at(Vec3 direction) const
{
    const Vec3 place = direction * radiusKm_;
    const float sea = seaAt(place);

    Ground ground;
    // The highlands roll by a couple of kilometres, the seas hardly at all.
    const float rough = relief_.fractal(place * (1.0f / 260.0f), 7);
    ground.heightKm = rough * (3.2f - 2.6f * sea) - 1.8f * sea;
    const float tint = relief_.fractal(place * (1.0f / 70.0f) + Vec3{31.0f, 7.0f, 19.0f}, 4);
    const Rgb highland{0.60f, 0.59f, 0.57f};
    const Rgb lava{0.29f, 0.29f, 0.31f};
    float brightness = 1.0f + 0.35f * tint;

    float cell = largestCellKm;
    for (int size = 0; size < craterSizes; ++size, cell *= 0.5f) {
        // A crater reaches at most half a cell from its middle, so only the
        // eight cells nearest to the place can touch it.
        const Vec3 at = place * (1.0f / cell);
        const int x0 = static_cast<int>(std::floor(at.x - 0.5f));
        const int y0 = static_cast<int>(std::floor(at.y - 0.5f));
        const int z0 = static_cast<int>(std::floor(at.z - 0.5f));
        const unsigned int cellSeed = seed_ + 97u * static_cast<unsigned int>(size);
        for (int i = 0; i < 8; ++i) {
            const int x = x0 + (i & 1);
            const int y = y0 + ((i >> 1) & 1);
            const int z = z0 + ((i >> 2) & 1);
            const float chance = cellValue(x, y, z, cellSeed, 0);
            if (chance >= craterChance) {
                continue;
            }
            const Vec3 middle{static_cast<float>(x) + cellValue(x, y, z, cellSeed, 1),
                static_cast<float>(y) + cellValue(x, y, z, cellSeed, 2),
                static_cast<float>(z) + cellValue(x, y, z, cellSeed, 3)};
            // Small craters are many, large ones few.
            const float pick = cellValue(x, y, z, cellSeed, 4);
            const float radius = smallestInCell + (largestInCell - smallestInCell) * pick * pick;
            const float distance = length(at - middle) / radius; // 1 at the rim
            if (distance >= rimReach) {
                continue;
            }
            // The lava of the seas drowned most of the craters older than it.
            if (size > 0 && chance >= craterChance * seaCraterChance
                && seaAt(middle * cell) > 0.5f) {
                continue;
            }
            const float depth = craterDepthKm(2.0f * radius * cell);
            const float fresh = cellValue(x, y, z, cellSeed, 5);
            if (distance < 1.0f) {
                // A bowl; the large ones have a flat floor.
                const float flat = std::clamp(radius * cell / 60.0f, 0.0f, 0.7f);
                const float wall = smooth(flat, 1.0f, distance);
                ground.heightKm += depth * (1.2f * wall - 1.0f);
            } else {
                const float out = (rimReach - distance) / (rimReach - 1.0f);
                ground.heightKm += 0.2f * depth * out * out;
            }
            // The youngest craters are still bright, with the dust they threw.
            if (fresh > 0.85f) {
                brightness += 0.5f * smooth(rimReach, 0.6f, distance);
            }
        }
    }
    ground.colour = blend(highland, lava, sea) * brightness;
    return ground;
}

std::vector<WorldSlice> makeWorldCap(const DefendedWorld& world, Vec3 mapCentre, Vec3 towardsSun)
{
    using namespace defended_world;
    const WorldPlace place = placeOf(world, mapCentre);
    const MoonGround ground(world.radiusKm, world.seed);
    const float unitsPerKm = place.radius / world.radiusKm;

    // Round the line from the world's centre up to the map's: `up` along it,
    // `side` and `ahead` across.
    const Vec3 up = normalized(mapCentre - place.centre);
    const Vec3 side{1.0f, 0.0f, 0.0f};
    const Vec3 ahead = normalized(cross(up, side));

    // The angle of each ring at the world's centre. Out to the horizon the
    // rings are evenly spaced as seen from the map, so the ground is as fine
    // everywhere on the screen.
    const float widest = angularRadiusOf(world);
    const float ratio = 1.0f / std::sin(widest);
    std::vector<float> ringAngles;
    for (int ring = 0; ring <= rings; ++ring) {
        const float seen = widest * static_cast<float>(ring) / static_cast<float>(rings);
        ringAngles.push_back(std::asin(std::min(1.0f, ratio * std::sin(seen))) - seen);
    }
    for (int ring = 1; ring <= ringsBeyond; ++ring) {
        ringAngles.push_back(ringAngles[static_cast<std::size_t>(rings)]
            + beyondDegrees * degrees * static_cast<float>(ring) / static_cast<float>(ringsBeyond));
    }
    const int ringCount = static_cast<int>(ringAngles.size());

    // Every point of the cap, ring after ring, with its colour.
    std::vector<Vec3> points;
    std::vector<Rgb> colours;
    points.reserve(static_cast<std::size_t>(ringCount * sectors));
    colours.reserve(points.capacity());
    for (const float angle : ringAngles) {
        for (int sector = 0; sector < sectors; ++sector) {
            const float turn = 2.0f * pi * static_cast<float>(sector) / static_cast<float>(sectors);
            const Vec3 direction = up * std::cos(angle)
                + (ahead * std::cos(turn) + side * std::sin(turn)) * std::sin(angle);
            const Ground here = ground.at(direction);
            points.push_back(place.centre + direction * (place.radius + here.heightKm * unitsPerKm));
            colours.push_back(here.colour);
        }
    }

    // The sun's light on each point, from the way the ground leans there,
    // between its neighbours (ADR-12). There is no air to soften the shade.
    SceneLight light;
    const Vec3 sun = normalized(towardsSun);
    light.sunPosition = sun * 1e7f;
    light.ambient = 0.03f;
    light.intensity = 1.15f;
    auto index = [](int ring, int sector) {
        return static_cast<std::size_t>(ring * sectors + (sector + sectors) % sectors);
    };
    std::vector<Rgb> lit(points.size());
    for (int ring = 0; ring < ringCount; ++ring) {
        for (int sector = 0; sector < sectors; ++sector) {
            const std::size_t here = index(ring, sector);
            Vec3 normal = up;
            if (ring > 0) {
                const Vec3 out = points[index(std::min(ring + 1, ringCount - 1), sector)]
                    - points[index(ring - 1, sector)];
                const Vec3 round = points[index(ring, sector + 1)] - points[index(ring, sector - 1)];
                normal = normalized(cross(round, out));
            }
            const Rgb colour = colours[here] * lightAt(light, points[here], normal);
            lit[here] = {std::min(colour.red, 1.0f), std::min(colour.green, 1.0f),
                std::min(colour.blue, 1.0f)};
        }
    }

    // Cut into slices, each with its own copy of the points on its edges.
    constexpr int perSlice = sectors / slices;
    static_assert(sectors % slices == 0);
    static_assert((perSlice + 1) * (rings + ringsBeyond + 1) < 65536);
    std::vector<WorldSlice> cap;
    for (int slice = 0; slice < slices; ++slice) {
        WorldSlice part;
        for (int ring = 0; ring < ringCount; ++ring) {
            for (int i = 0; i <= perSlice; ++i) {
                const std::size_t from = index(ring, slice * perSlice + i);
                part.points.push_back(points[from]);
                part.colours.push_back(lit[from]);
            }
        }
        for (int ring = 0; ring + 1 < ringCount; ++ring) {
            for (int i = 0; i < perSlice; ++i) {
                const auto a = static_cast<unsigned short>(ring * (perSlice + 1) + i);
                const auto b = static_cast<unsigned short>(a + 1);
                const auto c = static_cast<unsigned short>(a + perSlice + 1);
                const auto d = static_cast<unsigned short>(c + 1);
                part.triangles.push_back({a, b, d});
                part.triangles.push_back({a, d, c});
            }
        }
        cap.push_back(std::move(part));
    }
    return cap;
}
