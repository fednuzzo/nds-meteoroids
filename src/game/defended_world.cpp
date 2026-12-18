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

// How high the ground stands at `distance` from the middle of a crater (1 at
// its rim), as a share of its depth: a bowl, its floor flat out to `flat`,
// and a raised rim that dies away.
float craterRelief(float distance, float flat)
{
    if (distance < 1.0f) {
        return 1.2f * smooth(flat, 1.0f, distance) - 1.0f;
    }
    const float out = std::max(0.0f, (rimReach - distance) / (rimReach - 1.0f));
    return 0.2f * out * out;
}

// The large ones have a flat floor.
float flatFloorOf(float radiusKm)
{
    return std::clamp(radiusKm / 60.0f, 0.0f, 0.7f);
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
            ground.heightKm += depth * craterRelief(distance, flatFloorOf(radius * cell));
            // The youngest craters are still bright, with the dust they threw.
            if (fresh > 0.85f) {
                brightness += 0.5f * smooth(rimReach, 0.6f, distance);
            }
        }
    }
    ground.colour = blend(highland, lava, sea) * brightness;
    return ground;
}

WorldGround::WorldGround(const DefendedWorld& world, Vec3 mapCentre, Vec3 towardsSun)
    : place_(placeOf(world, mapCentre))
    , unitsPerKm_(place_.radius / world.radiusKm)
    , up_(normalized(mapCentre - place_.centre))
    , dust_(world.seed + 2u)
{
    using namespace defended_world;
    const MoonGround ground(world.radiusKm, world.seed);

    // Round the line from the world's centre up to the map's: `up_` along
    // it, `side` and `ahead` across.
    const Vec3 side{1.0f, 0.0f, 0.0f};
    const Vec3 ahead = normalized(cross(up_, side));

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
    ringCount_ = static_cast<int>(ringAngles.size());

    // Every point of the cap, ring after ring, with its colour.
    points_.reserve(static_cast<std::size_t>(ringCount_ * sectors));
    colours_.reserve(points_.capacity());
    for (const float angle : ringAngles) {
        for (int sector = 0; sector < sectors; ++sector) {
            const float turn = 2.0f * pi * static_cast<float>(sector) / static_cast<float>(sectors);
            const Vec3 direction = up_ * std::cos(angle)
                + (ahead * std::cos(turn) + side * std::sin(turn)) * std::sin(angle);
            const Ground here = ground.at(direction);
            points_.push_back(
                place_.centre + direction * (place_.radius + here.heightKm * unitsPerKm_));
            colours_.push_back(here.colour);
        }
    }

    // There is no air to soften the shade.
    light_.sunPosition = normalized(towardsSun) * 1e7f;
    light_.ambient = 0.03f;
    light_.intensity = 1.15f;
    lit_.resize(points_.size());
    for (int ring = 0; ring < ringCount_; ++ring) {
        for (int sector = 0; sector < sectors; ++sector) {
            lightUp(ring, sector);
        }
    }
}

const WorldPlace& WorldGround::place() const
{
    return place_;
}

std::size_t WorldGround::indexOf(int ring, int sector) const
{
    using defended_world::sectors;
    return static_cast<std::size_t>(ring * sectors + (sector + sectors) % sectors);
}

void WorldGround::lightUp(int ring, int sector)
{
    // Between its neighbours (ADR-12).
    const std::size_t here = indexOf(ring, sector);
    Vec3 normal = up_;
    if (ring > 0) {
        const Vec3 out = points_[indexOf(std::min(ring + 1, ringCount_ - 1), sector)]
            - points_[indexOf(ring - 1, sector)];
        const Vec3 round = points_[indexOf(ring, sector + 1)] - points_[indexOf(ring, sector - 1)];
        normal = normalized(cross(round, out));
    }
    const Rgb colour = colours_[here] * lightAt(light_, points_[here], normal);
    lit_[here] = {std::min(colour.red, 1.0f), std::min(colour.green, 1.0f),
        std::min(colour.blue, 1.0f)};
}

namespace {
constexpr int sectorsPerSlice = defended_world::sectors / defended_world::slices;
static_assert(defended_world::sectors % defended_world::slices == 0);
static_assert(
    (sectorsPerSlice + 1) * (defended_world::rings + defended_world::ringsBeyond + 1) < 65536);
} // namespace

// Each slice has its own copy of the points on its edges.
WorldSlice WorldGround::slice(int which, bool withTriangles) const
{
    WorldSlice part;
    part.points.reserve(static_cast<std::size_t>(ringCount_ * (sectorsPerSlice + 1)));
    part.colours.reserve(part.points.capacity());
    for (int ring = 0; ring < ringCount_; ++ring) {
        for (int i = 0; i <= sectorsPerSlice; ++i) {
            const std::size_t from = indexOf(ring, which * sectorsPerSlice + i);
            part.points.push_back(points_[from]);
            part.colours.push_back(lit_[from]);
        }
    }
    for (int ring = 0; withTriangles && ring + 1 < ringCount_; ++ring) {
        for (int i = 0; i < sectorsPerSlice; ++i) {
            const auto a = static_cast<unsigned short>(ring * (sectorsPerSlice + 1) + i);
            const auto b = static_cast<unsigned short>(a + 1);
            const auto c = static_cast<unsigned short>(a + sectorsPerSlice + 1);
            const auto d = static_cast<unsigned short>(c + 1);
            part.triangles.push_back({a, b, d});
            part.triangles.push_back({a, d, c});
        }
    }
    return part;
}

std::vector<int> WorldGround::dig(const WorldCrater& crater)
{
    using namespace defended_world;
    const Vec3 out = normalized(crater.at - place_.centre);
    const Vec3 helper = std::abs(out.x) < 0.9f ? Vec3{1.0f, 0.0f, 0.0f} : Vec3{0.0f, 0.0f, 1.0f};
    const Vec3 one = normalized(cross(out, helper));
    const Vec3 other = cross(out, one);
    const float radiusKm = crater.radius / unitsPerKm_;
    const float depth = craterDepthKm(2.0f * radiusKm) * unitsPerKm_;
    const float flat = flatFloorOf(radiusKm);
    const Rgb paleDust{1.35f, 1.32f, 1.24f}; // brighter than any old ground

    std::vector<std::size_t> changed;
    for (std::size_t i = 0; i < points_.size(); ++i) {
        const Vec3 offset = points_[i] - crater.at;
        const float across = dot(offset, one);
        const float along = dot(offset, other);
        // Measured over the ground, whatever its height there.
        const float distance = std::hypot(across, along) / crater.radius;
        if (distance >= world_crater::dustReach || dot(points_[i] - place_.centre, out) < 0.0f) {
            continue;
        }
        const Vec3 direction = normalized(points_[i] - place_.centre);
        points_[i] = points_[i] + direction * (depth * craterRelief(distance, flat));

        // The dust: whole in the crater and on its rim, then in rays.
        const float thrown = smooth(world_crater::dustReach, 1.0f, distance);
        const float way = std::max(1e-3f, std::hypot(across, along));
        const Vec3 around{3.6f * across / way, 3.6f * along / way, crater.at.x * 0.37f};
        const float ray = smooth(-0.15f, 0.35f, dust_.fractal(around, 2));
        const float amount = distance < 1.0f ? 0.55f : 0.9f * thrown * (0.12f + 0.88f * ray);
        // Less and less where there is fresh dust already.
        const float room = std::clamp((1.2f - colours_[i].red) / 0.6f, 0.0f, 1.0f);
        colours_[i] = blend(colours_[i], paleDust, amount * room);
        changed.push_back(i);
    }

    // The light changes there and one point further.
    std::vector<int> slicesChanged;
    std::vector<bool> done(points_.size(), false);
    auto lightOnce = [&](int ring, int sector) {
        const std::size_t here = indexOf(ring, sector);
        if (!done[here]) {
            done[here] = true;
            lightUp(ring, sector);
        }
    };
    for (const std::size_t i : changed) {
        const int ring = static_cast<int>(i) / sectors;
        const int sector = static_cast<int>(i) % sectors;
        for (int r = std::max(0, ring - 1); r <= std::min(ringCount_ - 1, ring + 1); ++r) {
            lightOnce(r, sector);
        }
        for (const int s : {sector - 1, sector, sector + 1}) {
            const int there = (s + sectors) % sectors;
            lightOnce(ring, there);
            slicesChanged.push_back(there / sectorsPerSlice);
            if (there % sectorsPerSlice == 0) { // on the edge of the one before too
                slicesChanged.push_back((there / sectorsPerSlice + slices - 1) % slices);
            }
        }
    }
    std::sort(slicesChanged.begin(), slicesChanged.end());
    slicesChanged.erase(
        std::unique(slicesChanged.begin(), slicesChanged.end()), slicesChanged.end());
    return slicesChanged;
}

std::vector<WorldSlice> makeWorldCap(const DefendedWorld& world, Vec3 mapCentre, Vec3 towardsSun)
{
    const WorldGround ground(world, mapCentre, towardsSun);
    std::vector<WorldSlice> cap;
    for (int slice = 0; slice < defended_world::slices; ++slice) {
        cap.push_back(ground.slice(slice));
    }
    return cap;
}
