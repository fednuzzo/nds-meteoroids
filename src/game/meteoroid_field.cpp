#include "meteoroid_field.h"

#include "meteoroid_bounce.h"
#include "meteoroid_hits.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace {

constexpr std::array<float, meteoroidSizeCount> speeds = {8.0f, 10.0f, 13.0f, 16.0f, 20.0f};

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

} // namespace

float speedOf(MeteoroidSize size)
{
    return speeds[static_cast<std::size_t>(size)];
}

float visibilityAt(float distance)
{
    using namespace meteoroid_field;
    const float t = std::clamp((farDistance - distance) / fadeDistance, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t); // eases in and out
}

MeteoroidField::MeteoroidField(unsigned int seed)
    : random_(seed)
{
}

void MeteoroidField::spawn(const BoundsSphere& bounds)
{
    using namespace meteoroid_field;
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const float radius = bounds.radius;

    // The path misses the centre by `offset` at most, so that the chord
    // 2·√(R² − offset²) is never shorter than the shortest allowed.
    const float halfChord = shortestChordInRadii * radius / 2.0f;
    const float farthestOffset = std::sqrt(radius * radius - halfChord * halfChord);
    const float offset = farthestOffset * std::sqrt(unit(random_)); // even over the disc

    const Vec3 direction = randomDirection(random_);
    const Vec3 closest = bounds.centre + sideways(direction, random_) * offset;
    const MeteoroidSize size = MeteoroidSize::Large;
    // Born on its path where it is farDistance from the centre, coming in.
    const float before = std::sqrt(farDistance * farDistance - offset * offset);
    const Vec3 start = closest - direction * before;

    Meteoroid meteoroid = makeMeteoroid(nextId_, size, static_cast<unsigned int>(random_()), start);
    meteoroid.velocity = direction * speedOf(size);
    meteoroid.visibility = 0.0f;
    meteoroids_.push_back(meteoroid);
    ++nextId_;
}

void MeteoroidField::spawnAimedAt(const BoundsSphere& bounds, Vec3 target)
{
    // Born as far out as the others, from anywhere round the sphere.
    const Vec3 start = bounds.centre + randomDirection(random_) * meteoroid_field::farDistance;
    const MeteoroidSize size = MeteoroidSize::Large;
    Meteoroid meteoroid = makeMeteoroid(nextId_, size, static_cast<unsigned int>(random_()), start);
    meteoroid.velocity = normalized(target - start) * speedOf(size);
    meteoroid.visibility = 0.0f;
    meteoroid.aimed = true;
    meteoroids_.push_back(meteoroid);
    ++nextId_;
}

void MeteoroidField::update(float seconds, const BoundsSphere& bounds, Difficulty difficulty,
    std::optional<Vec3> ship)
{
    if (seconds <= 0.0f) {
        return;
    }
    sinceSpawn_ += seconds;
    const auto large = std::count_if(meteoroids_.begin(), meteoroids_.end(),
        [](const Meteoroid& m) { return m.size == MeteoroidSize::Large; });
    if (sinceSpawn_ >= meteoroidSpawnSecondsOf(difficulty) && large < mostLargeMeteoroidsOf(difficulty)) {
        std::uniform_real_distribution<float> chance(0.0f, 1.0f);
        if (chance(random_) < meteoroid_field::aimedShare && ship) {
            spawnAimedAt(bounds, *ship);
        } else {
            spawn(bounds);
        }
        sinceSpawn_ = 0.0f;
    }

    for (Meteoroid& meteoroid : meteoroids_) {
        meteoroid.position = meteoroid.position + meteoroid.velocity * seconds;
        spin(meteoroid, seconds);
    }

    // Those that touch bounce off each other, wherever they are.
    for (std::size_t i = 0; i < meteoroids_.size(); ++i) {
        for (std::size_t j = i + 1; j < meteoroids_.size(); ++j) {
            bounce(meteoroids_[i], meteoroids_[j]);
        }
    }

    for (Meteoroid& meteoroid : meteoroids_) {
        const Vec3 fromCentre = meteoroid.position - bounds.centre;
        const float distance = length(fromCentre);
        meteoroid.visibility = visibilityAt(distance);
        if (distance < bounds.radius) {
            meteoroid.entered = true;
        }

        // Out the other side: once in, now wholly outside the sphere, flying
        // away from it. A piece born outside and going away never entered.
        const bool goingAway = dot(fromCentre, meteoroid.velocity) > 0.0f;
        if (meteoroid.entered && !meteoroid.gotPast && goingAway
            && distance > bounds.radius + radiusOf(meteoroid.size)) {
            meteoroid.gotPast = true;
            ++passed_;
        }
    }

    // Faded away, far off and still going.
    std::erase_if(meteoroids_, [&bounds](const Meteoroid& meteoroid) {
        const Vec3 fromCentre = meteoroid.position - bounds.centre;
        return dot(fromCentre, meteoroid.velocity) > 0.0f
            && length(fromCentre) >= meteoroid_field::farDistance;
    });
}

int MeteoroidField::hitWith(Lasers& lasers, Difficulty difficulty)
{
    const std::vector<Laser>& flying = lasers.inFlight();
    std::vector<std::size_t> spentLasers;
    std::vector<bool> isHit(meteoroids_.size(), false);

    for (std::size_t l = 0; l < flying.size(); ++l) {
        const Laser& laser = flying[l];
        const Vec3 from = laser.sweptFrom();
        // The first meteoroid on its way, if it touches any.
        std::optional<std::size_t> first;
        float firstAlong = std::numeric_limits<float>::max();
        for (std::size_t m = 0; m < meteoroids_.size(); ++m) {
            if (!laserHits(from, laser.head, meteoroids_[m])) {
                continue;
            }
            const float along = dot(meteoroids_[m].position - from, laser.direction);
            if (along < firstAlong) {
                firstAlong = along;
                first = m;
            }
        }
        if (first) {
            isHit[*first] = true;
            spentLasers.push_back(l);
        }
    }
    if (spentLasers.empty()) {
        return 0;
    }
    lasers.removeAt(spentLasers);

    int hits = 0;
    std::vector<Meteoroid> remaining;
    for (std::size_t m = 0; m < meteoroids_.size(); ++m) {
        if (!isHit[m]) {
            remaining.push_back(meteoroids_[m]);
            continue;
        }
        ++hits;
        for (Meteoroid piece : splitOf(meteoroids_[m], difficulty,
                 static_cast<unsigned int>(random_()))) {
            piece.id = nextId_;
            ++nextId_;
            remaining.push_back(piece);
        }
    }
    meteoroids_ = std::move(remaining);
    destroyed_ += hits;
    return hits;
}

void MeteoroidField::add(Meteoroid meteoroid)
{
    meteoroid.id = nextId_;
    ++nextId_;
    meteoroids_.push_back(meteoroid);
}

std::optional<Vec3> MeteoroidField::bounceOffSphere(Vec3 centre, float radius, Vec3 sphereVelocity)
{
    for (Meteoroid& meteoroid : meteoroids_) {
        if (::bounceOffSphere(meteoroid, centre, radius, sphereVelocity)) {
            return normalized(meteoroid.position - centre);
        }
    }
    return std::nullopt;
}

bool MeteoroidField::clearAround(Vec3 centre, float radius) const
{
    return std::none_of(meteoroids_.begin(), meteoroids_.end(), [&](const Meteoroid& meteoroid) {
        return length(meteoroid.position - centre) < radius + radiusOf(meteoroid.size);
    });
}

const std::vector<Meteoroid>& MeteoroidField::meteoroids() const
{
    return meteoroids_;
}

int MeteoroidField::passed() const
{
    return passed_;
}

int MeteoroidField::destroyed() const
{
    return destroyed_;
}

void MeteoroidField::clear()
{
    meteoroids_.clear();
    passed_ = 0;
    destroyed_ = 0;
    sinceSpawn_ = longAgo;
}
