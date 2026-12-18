#include "meteoroid_field.h"

#include "meteoroid_bounce.h"
#include "meteoroid_hits.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace {

constexpr std::array<float, meteoroidSizeCount> speeds = {4.0f, 6.0f, 8.0f, 10.0f, 13.0f, 16.0f, 20.0f};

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

float paceOf(const Meteoroid& meteoroid)
{
    return meteoroid.slow ? meteoroid_field::slowSpeed : speedOf(meteoroid.size);
}

float visibilityAt(float distance)
{
    using namespace meteoroid_field;
    const float t = std::clamp((farDistance - distance) / fadeDistance, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t); // eases in and out
}

float aimedShareAt(float shipDistance, float defenceRadius, float explorationRadius)
{
    using namespace meteoroid_field;
    if (shipDistance <= defenceRadius || explorationRadius <= defenceRadius) {
        return aimedShare;
    }
    const float out = std::clamp(
        (shipDistance - defenceRadius) / (explorationRadius - defenceRadius), 0.0f, 1.0f);
    return aimedShare + out * (farAimedShare - aimedShare);
}

MeteoroidField::MeteoroidField(unsigned int seed)
    : random_(seed)
{
}

void MeteoroidField::comeDown(const DefenceCorridor& corridor, std::optional<WorldPlace> world)
{
    corridor_ = corridor;
    world_ = world;
}

void MeteoroidField::moveFalling(Meteoroid& meteoroid, float seconds)
{
    // Just got past, broken off one that had, or knocked off its way: the
    // fall begins from here, as it is going now.
    if (!meteoroid.fall
        || !(meteoroid.velocity == fallVelocity(*meteoroid.fall, meteoroid.fall->seconds))) {
        meteoroid.fall = startFall(meteoroid.position, meteoroid.velocity, *world_, meteoroid.seed);
    }
    WorldFall& fall = *meteoroid.fall;
    fall.seconds = std::min(fall.seconds + seconds, world_fall::fallSeconds);
    meteoroid.position = fallPosition(fall, fall.seconds);
    meteoroid.velocity = fallVelocity(fall, fall.seconds);
}

CorridorPath MeteoroidField::wayIn(MeteoroidSize size, std::optional<Vec3> awayFrom)
{
    using namespace meteoroid_field;
    CorridorPath path = pathDown(*corridor_, random_, farDistance, radiusOf(size));
    // With the ship up there, it comes from farther still.
    if (awayFrom && length(path.start - *awayFrom) < clearOfShipAtBirth + radiusOf(size)) {
        path.start = path.start - path.direction * (clearOfShipAtBirth + radiusOf(size));
    }
    return path;
}

MeteoroidSize MeteoroidField::nextSize()
{
    using namespace meteoroid_field;
    if (!corridor_) {
        return MeteoroidSize::Large;
    }
    ++bornDown_;
    if (bornDown_ % colossalEvery == firstColossal) {
        const bool oneAlready = std::any_of(meteoroids_.begin(), meteoroids_.end(),
            [](const Meteoroid& m) { return m.size == MeteoroidSize::Colossal && !m.fall; });
        return oneAlready ? MeteoroidSize::Huge : MeteoroidSize::Colossal;
    }
    return bornDown_ % hugeEvery == firstHuge ? MeteoroidSize::Huge : MeteoroidSize::Large;
}

Meteoroid& MeteoroidField::launch(MeteoroidSize size, Vec3 start, Vec3 direction)
{
    Meteoroid meteoroid = makeMeteoroid(nextId_, size, static_cast<unsigned int>(random_()), start);
    meteoroid.velocity = direction * speedOf(size);
    meteoroid.visibility = 0.0f;
    meteoroids_.push_back(meteoroid);
    ++nextId_;
    return meteoroids_.back();
}

void MeteoroidField::spawn(const BoundsSphere& bounds, std::optional<Vec3> awayFrom)
{
    using namespace meteoroid_field;
    const MeteoroidSize size = nextSize();
    if (corridor_) {
        const CorridorPath path = wayIn(size, awayFrom);
        launch(size, path.start, path.direction);
        return;
    }
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const float radius = bounds.radius;

    // The path misses the centre by `offset` at most, so that the chord
    // 2·√(R² − offset²) is never shorter than the shortest allowed.
    const float halfChord = shortestChordInRadii * radius / 2.0f;
    const float farthestOffset = std::sqrt(radius * radius - halfChord * halfChord);

    Vec3 direction{};
    Vec3 start{};
    for (int attempt = 0; attempt < birthTries; ++attempt) {
        const float offset = farthestOffset * std::sqrt(unit(random_)); // even over the disc
        direction = randomDirection(random_);
        const Vec3 closest = bounds.centre + sideways(direction, random_) * offset;
        // Born on its path where it is farDistance from the centre, coming in.
        const float before = std::sqrt(farDistance * farDistance - offset * offset);
        start = closest - direction * before;
        if (!awayFrom || length(start - *awayFrom) >= clearOfShipAtBirth) {
            break;
        }
    }
    launch(size, start, direction);
}

void MeteoroidField::spawnAimedAt(const BoundsSphere& bounds, Vec3 target)
{
    // Born as far out as the others, from anywhere round the sphere, but not
    // right beside its target; or over the corridor, like all the others.
    const MeteoroidSize size = nextSize();
    Vec3 start{};
    if (corridor_) {
        start = wayIn(size, target).start;
    } else {
        for (int attempt = 0; attempt < meteoroid_field::birthTries; ++attempt) {
            start = bounds.centre + randomDirection(random_) * meteoroid_field::farDistance;
            if (length(start - target) >= meteoroid_field::clearOfShipAtBirth) {
                break;
            }
        }
    }
    launch(size, start, normalized(target - start)).aimed = true;
}

void MeteoroidField::update(float seconds, const BoundsSphere& bounds, Difficulty difficulty,
    std::optional<Vec3> ship, float explorationRadius, bool spawning)
{
    landings_.clear();
    if (seconds <= 0.0f) {
        return;
    }
    if (ship) {
        lastShip_ = ship;
    }
    // Whoever looks: the ship, where it was last, or else the centre.
    const Vec3 viewer = lastShip_.value_or(bounds.centre);

    for (MeteoroidBurst& burst : bursts_) {
        burst.seconds += seconds;
    }
    std::erase_if(bursts_, [](const MeteoroidBurst& burst) {
        return burst.seconds >= meteoroid_damage::burstSeconds;
    });

    sinceSpawn_ += seconds;
    const auto large = std::count_if(meteoroids_.begin(), meteoroids_.end(),
        [](const Meteoroid& m) { return m.size <= MeteoroidSize::Large && !m.fall; });
    if (spawning && sinceSpawn_ >= meteoroidSpawnSecondsOf(difficulty)
        && large < mostLargeMeteoroidsOf(difficulty)) {
        std::uniform_real_distribution<float> chance(0.0f, 1.0f);
        float share = 0.0f;
        if (ship) {
            // How far the ship has strayed, measured as from the sphere.
            const float shipDistance = corridor_
                ? bounds.radius + distanceFromCorridor(*corridor_, *ship)
                : length(*ship - bounds.centre);
            share = aimedShareAt(shipDistance, bounds.radius, explorationRadius);
        }
        if (chance(random_) < share) {
            spawnAimedAt(bounds, *ship);
        } else {
            spawn(bounds, lastShip_);
        }
        sinceSpawn_ = 0.0f;
    }

    for (Meteoroid& meteoroid : meteoroids_) {
        if (world_ && meteoroid.gotPast) {
            moveFalling(meteoroid, seconds);
        } else {
            if (corridor_ && meteoroid.swerving) {
                comeBackTo(meteoroid, corridor_->flow, seconds);
            }
            meteoroid.position = meteoroid.position + meteoroid.velocity * seconds;
        }
        spin(meteoroid, seconds);
        for (MeteoroidStrike& strike : meteoroid.strikes) {
            strike.seconds += seconds;
        }
    }

    // Those that touch bounce off each other, wherever they are.
    for (std::size_t i = 0; i < meteoroids_.size(); ++i) {
        for (std::size_t j = i + 1; j < meteoroids_.size(); ++j) {
            Meteoroid& a = meteoroids_[i];
            Meteoroid& b = meteoroids_[j];
            if (!bounce(a, b) || !corridor_ || !(isHard(a.size) || isHard(b.size))) {
                continue;
            }
            // The larger one fills the way down: the other goes round it.
            if (radiusOf(a.size) < radiusOf(b.size)) {
                slideRound(a, b, corridor_->flow);
            } else if (radiusOf(b.size) < radiusOf(a.size)) {
                slideRound(b, a, corridor_->flow);
            }
        }
    }

    // However far it is, its look changes no faster than fadeSeconds allow.
    const float mostChange = seconds / meteoroid_field::fadeSeconds;
    for (Meteoroid& meteoroid : meteoroids_) {
        const Vec3 fromCentre = meteoroid.position - bounds.centre;
        const float distance = length(fromCentre);
        // One that falls is followed by eye all the way down.
        const float wanted =
            meteoroid.fall ? 1.0f : visibilityAt(length(meteoroid.position - viewer));
        meteoroid.visibility = std::clamp(wanted,
            meteoroid.visibility - mostChange, meteoroid.visibility + mostChange);
        if (distance < bounds.radius) {
            meteoroid.entered = true;
        }

        // Down the corridor, or out the other side: once in, now wholly outside the sphere, flying
        // away from it. A piece born outside and going away never entered.
        const bool goingAway = dot(fromCentre, meteoroid.velocity) > 0.0f;
        const float size = radiusOf(meteoroid.size);
        const bool out = corridor_
            ? pastCorridor(*corridor_, meteoroid.position, meteoroid.velocity, size)
            : meteoroid.entered && goingAway && distance > bounds.radius + size;
        if (out && !meteoroid.gotPast) {
            meteoroid.gotPast = true;
            ++passed_;
        }
    }

    // Down on the ground of the world.
    std::erase_if(meteoroids_, [this](const Meteoroid& meteoroid) {
        const bool down = meteoroid.fall && meteoroid.fall->seconds >= world_fall::fallSeconds;
        if (down) {
            landings_.push_back({meteoroid.position, meteoroid.size, meteoroid.seed});
        }
        return down;
    });

    // Faded away, far off and still going, far from the ship too.
    std::erase_if(meteoroids_, [&bounds, viewer](const Meteoroid& meteoroid) {
        if (meteoroid.fall) {
            return false;
        }
        const Vec3 fromCentre = meteoroid.position - bounds.centre;
        return dot(fromCentre, meteoroid.velocity) > 0.0f
            && length(fromCentre) >= meteoroid_field::farDistance
            && length(meteoroid.position - viewer) >= meteoroid_field::farDistance
            && meteoroid.visibility <= 0.0f;
    });
}

std::vector<MeteoroidSize> MeteoroidField::hitWith(Lasers& lasers, Difficulty difficulty)
{
    dents_ = 0;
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
            spentLasers.push_back(l);
            Meteoroid& struck = meteoroids_[*first];
            if (takeHit(struck, laser.shot, strikePoint(struck, from, laser.direction))) {
                if (damageOf(struck) >= 1.0f) {
                    isHit[*first] = true;
                } else {
                    ++dents_;
                }
            }
        }
    }
    if (spentLasers.empty()) {
        return {};
    }
    lasers.removeAt(spentLasers);

    std::vector<MeteoroidSize> hits;
    std::vector<Meteoroid> remaining;
    for (std::size_t m = 0; m < meteoroids_.size(); ++m) {
        if (!isHit[m]) {
            remaining.push_back(meteoroids_[m]);
            continue;
        }
        hits.push_back(meteoroids_[m].size);
        if (isHard(meteoroids_[m].size)) {
            bursts_.push_back({meteoroids_[m].position, radiusOf(meteoroids_[m].size),
                meteoroids_[m].seed, 0.0f});
        }
        for (Meteoroid piece : splitOf(meteoroids_[m], difficulty,
                 static_cast<unsigned int>(random_()))) {
            piece.id = nextId_;
            ++nextId_;
            remaining.push_back(piece);
        }
    }
    meteoroids_ = std::move(remaining);
    destroyed_ += static_cast<int>(hits.size());
    return hits;
}

void MeteoroidField::add(Meteoroid meteoroid)
{
    meteoroid.id = nextId_;
    ++nextId_;
    meteoroids_.push_back(meteoroid);
}

std::optional<MeteoroidField::Knock> MeteoroidField::bounceOffSphere(
    Vec3 centre, float radius, Vec3 sphereVelocity)
{
    for (Meteoroid& meteoroid : meteoroids_) {
        if (::bounceOffSphere(meteoroid, centre, radius, sphereVelocity)) {
            const Vec3 between = meteoroid.position - centre;
            return Knock{normalized(between), isHard(meteoroid.size),
                std::max(0.0f, radius + radiusOf(meteoroid.size) - length(between)),
                meteoroid.velocity};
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

const std::vector<MeteoroidBurst>& MeteoroidField::bursts() const
{
    return bursts_;
}

int MeteoroidField::dents() const
{
    return dents_;
}

int MeteoroidField::destroyed() const
{
    return destroyed_;
}

const std::vector<MeteoroidField::Landing>& MeteoroidField::landings() const
{
    return landings_;
}

void MeteoroidField::clear()
{
    meteoroids_.clear();
    landings_.clear();
    passed_ = 0;
    destroyed_ = 0;
    dents_ = 0;
    bursts_.clear();
    bornDown_ = 0;
    sinceSpawn_ = longAgo;
    lastShip_.reset();
}
