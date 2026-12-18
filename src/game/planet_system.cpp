#include "planet_system.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

constexpr float pi = 3.14159265358979f;
constexpr float fullTurn = 2.0f * pi;

float radians(float degrees)
{
    return degrees * pi / 180.0f;
}

float uniform(std::mt19937& random, float smallest, float largest)
{
    return std::uniform_real_distribution<float>(smallest, largest)(random);
}

const Vec3 up{0.0f, 1.0f, 0.0f};

// The level direction reached by turning X by `angle` round the vertical.
Vec3 levelDirection(float angle)
{
    return rotated(Vec3{1.0f, 0.0f, 0.0f}, up, angle);
}

// The vertical leant by `tilt` radians round the level `hinge`.
Vec3 leanedUp(Vec3 hinge, float tilt)
{
    return normalized(rotated(up, hinge, tilt));
}

// The vertical leant by up to `largestTiltDegrees`, round a hinge of its own.
Vec3 leaningAxis(std::mt19937& random, float largestTiltDegrees)
{
    const Vec3 hinge = levelDirection(uniform(random, 0.0f, fullTurn));
    return leanedUp(hinge, uniform(random, 0.0f, radians(largestTiltDegrees)));
}

// `direction` laid flat on the plane at right angles to `axis`.
Vec3 ontoPlane(Vec3 direction, Vec3 axis)
{
    return normalized(direction - axis * dot(direction, axis));
}

// The kinds of the system: the Earth, then two or three others, one gas
// giant at most; with five planets a second rocky, icy or Earth-like one.
std::vector<PlanetKind> kindsOf(std::mt19937& random, int count)
{
    std::vector<PlanetKind> others{PlanetKind::Rocky, PlanetKind::Gas, PlanetKind::Ice};
    std::shuffle(others.begin(), others.end(), random);

    std::vector<PlanetKind> kinds{PlanetKind::Earth};
    for (PlanetKind kind : others) {
        if (static_cast<int>(kinds.size()) < count) {
            kinds.push_back(kind);
        }
    }
    const PlanetKind extras[] = {PlanetKind::Earth, PlanetKind::Rocky, PlanetKind::Ice};
    while (static_cast<int>(kinds.size()) < count) {
        kinds.push_back(extras[std::uniform_int_distribution<int>(0, 2)(random)]);
    }
    // Which orbit each one gets.
    std::shuffle(kinds.begin(), kinds.end(), random);
    return kinds;
}

} // namespace

RadiusRange radiusRangeOf(PlanetKind kind)
{
    switch (kind) {
    case PlanetKind::Gas:
        return {96.0f, 120.0f};
    case PlanetKind::Earth:
        return {64.0f, 88.0f};
    case PlanetKind::Ice:
        return {48.0f, 72.0f};
    case PlanetKind::Rocky:
        return {32.0f, 48.0f};
    }
    return {32.0f, 48.0f};
}

std::vector<PlanetPlan> planPlanetSystem(unsigned int seed, Vec3 inView)
{
    using namespace planet_system;
    std::mt19937 random(seed);

    const int count = std::uniform_int_distribution<int>(fewestPlanets, mostPlanets)(random);
    std::vector<PlanetPlan> plans;
    for (PlanetKind kind : kindsOf(random, count)) {
        const RadiusRange range = radiusRangeOf(kind);
        PlanetPlan plan;
        plan.kind = kind;
        plan.radius = uniform(random, range.smallest, range.largest);
        plan.surfaceSeed = static_cast<unsigned int>(random());
        plans.push_back(plan);
    }

    // The distances, from the innermost orbit outwards. Between two
    // neighbours there must be room for both planets and the margin; what
    // is left of the room is shared out at random, so the orbits are not
    // evenly spaced.
    float needed = 0.0f;
    for (std::size_t i = 0; i + 1 < plans.size(); ++i) {
        needed += plans[i].radius + plans[i + 1].radius + orbitMargin;
    }
    const float spare = std::max(0.0f, outermostOrbit - innermostOrbit - needed);
    std::vector<float> shares;
    float allShares = 0.0f;
    for (std::size_t i = 0; i <= plans.size(); ++i) {
        shares.push_back(uniform(random, 0.0f, 1.0f));
        allShares += shares.back();
    }
    float distance = innermostOrbit;
    for (std::size_t i = 0; i < plans.size(); ++i) {
        if (i > 0) {
            distance += plans[i - 1].radius + plans[i].radius + orbitMargin;
        }
        distance += spare * shares[i] / allShares;
        plans[i].orbit.distance = distance;
    }

    // Where each planet starts: spread all round, each with its share of a
    // turn, give or take a quarter of a share. The Earth's share is where
    // the player first looks, and its orbit leans round that direction, so
    // that the Earth is in view on entering, at the height of the gaze.
    const std::size_t earth = static_cast<std::size_t>(
        std::find_if(plans.begin(), plans.end(),
            [](const PlanetPlan& plan) { return plan.kind == PlanetKind::Earth; })
        - plans.begin());
    const Vec3 levelGaze = normalized(Vec3{inView.x, 0.0f, inView.z});
    const float gazeAngle = std::atan2(-levelGaze.z, levelGaze.x); // see levelDirection
    const float share = fullTurn / static_cast<float>(plans.size());

    for (std::size_t i = 0; i < plans.size(); ++i) {
        PlanetPlan& plan = plans[i];
        Orbit& orbit = plan.orbit;
        const float tilt = uniform(random, 0.0f, radians(largestOrbitTiltDegrees));
        if (i == earth) {
            orbit.axis = leanedUp(levelGaze, tilt);
            orbit.start = ontoPlane(inView, orbit.axis);
        } else {
            orbit.axis = leanedUp(levelDirection(uniform(random, 0.0f, fullTurn)), tilt);
            const float place = static_cast<float>(i) - static_cast<float>(earth);
            const float angle = gazeAngle + place * share + uniform(random, -0.25f, 0.25f) * share;
            orbit.start = ontoPlane(levelDirection(angle), orbit.axis);
        }
        const float farOut = (orbit.distance - innermostOrbit) / (outermostOrbit - innermostOrbit);
        orbit.periodSeconds = shortestOrbitSeconds
            + std::clamp(farOut, 0.0f, 1.0f) * (longestOrbitSeconds - shortestOrbitSeconds);

        plan.spin.axis = leaningAxis(random, largestSpinTiltDegrees);
        plan.spin.periodSeconds = uniform(random, shortestSpinSeconds, longestSpinSeconds);
    }
    return plans;
}

SystemPlanet makeSystemPlanet(const PlanetPlan& plan, Vec3 centre, int splits)
{
    const Vec3 start = centre + plan.orbit.start * plan.orbit.distance;
    if (plan.kind == PlanetKind::Earth) {
        Planet earth;
        earth.kind = plan.kind;
        earth.centre = start;
        earth.radius = plan.radius;
        return {plan, earth};
    }
    return {plan, makePlanet(recipeFor(plan.kind), start, plan.radius, plan.surfaceSeed, splits)};
}

std::vector<SystemPlanet> makePlanetSystem(Vec3 centre, unsigned int seed, Vec3 inView,
    int splits)
{
    std::vector<SystemPlanet> system;
    for (const PlanetPlan& plan : planPlanetSystem(seed, inView)) {
        system.push_back(makeSystemPlanet(plan, centre, splits));
    }
    return system;
}

PlanetPose poseAt(const PlanetPlan& plan, Vec3 centre, float seconds)
{
    // Only the part of a turn that is not yet complete: the angles stay
    // small, and precise, however long the scene runs.
    const float orbitTurn = std::fmod(seconds, plan.orbit.periodSeconds) / plan.orbit.periodSeconds;
    const float spinTurn = std::fmod(seconds, plan.spin.periodSeconds) / plan.spin.periodSeconds;

    PlanetPose pose;
    pose.centre = centre
        + rotated(plan.orbit.start, plan.orbit.axis, orbitTurn * fullTurn) * plan.orbit.distance;
    pose.spinAxis = plan.spin.axis;
    pose.spinAngle = spinTurn * fullTurn;
    return pose;
}
