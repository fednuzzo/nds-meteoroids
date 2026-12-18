#include "meteoroid_bounce.h"

#include "meteoroid_field.h"

#include <cmath>

namespace {

// A meteoroid's weight, in proportion: it grows with its volume.
float weightOf(const Meteoroid& meteoroid)
{
    const float radius = radiusOf(meteoroid.size);
    return radius * radius * radius;
}

// `velocity` brought to the meteoroid's own speed (its size's, or slow for
// the tutorial's slow ones), keeping its way;
// if it has next to no way left, it goes along `fallback` instead.
Vec3 atSpeedOfSize(const Meteoroid& meteoroid, Vec3 velocity, Vec3 fallback)
{
    const Vec3 way = length(velocity) > 1e-4f ? normalized(velocity) : fallback;
    return way * paceOf(meteoroid);
}

} // namespace

bool touching(const Meteoroid& a, const Meteoroid& b)
{
    return length(b.position - a.position) < radiusOf(a.size) + radiusOf(b.size);
}

bool bounce(Meteoroid& a, Meteoroid& b)
{
    if (!touching(a, b)) {
        return false;
    }
    const Vec3 between = b.position - a.position;
    const float distance = length(between);
    // From a's centre towards b's; any line will do if they sit on each other.
    const Vec3 normal = distance > 1e-6f ? between * (1.0f / distance) : Vec3{1.0f, 0.0f, 0.0f};

    // How fast they are closing in along that line: not at all, no bounce.
    const float closing = dot(a.velocity - b.velocity, normal);
    if (closing <= 0.0f) {
        return false;
    }

    // A springy knock between two balls of these weights.
    const float weightA = weightOf(a);
    const float weightB = weightOf(b);
    const float total = weightA + weightB;
    const Vec3 knockedA = a.velocity - normal * (2.0f * weightB / total * closing);
    const Vec3 knockedB = b.velocity + normal * (2.0f * weightA / total * closing);
    const float overlap = radiusOf(a.size) + radiusOf(b.size) - distance;
    if (isHard(a.size) != isHard(b.size)) {
        Meteoroid& light = isHard(a.size) ? b : a;
        const Vec3 away = isHard(a.size) ? normal : normal * -1.0f;
        light.velocity = atSpeedOfSize(light, isHard(a.size) ? knockedB : knockedA, away);
        light.position = light.position + away * overlap;
        return true;
    }
    a.velocity = atSpeedOfSize(a, knockedA, normal * -1.0f);
    b.velocity = atSpeedOfSize(b, knockedB, normal);

    // Pushed apart just enough, the lighter one the more.
    a.position = a.position - normal * (overlap * weightB / total);
    b.position = b.position + normal * (overlap * weightA / total);
    return true;
}

void slideRound(Meteoroid& light, const Meteoroid& heavy, Vec3 flow)
{
    const Vec3 between = light.position - heavy.position;
    const Vec3 outward = length(between) > 1e-6f ? normalized(between) : flow * -1.0f;
    if (dot(outward, flow) >= 0.0f) {
        return; // already below it: nothing in the way
    }
    // Along its surface, the way that goes down; right on top of it, any way.
    Vec3 along = flow - outward * dot(flow, outward);
    if (length(along) < 0.05f) {
        const Vec3 helper = std::abs(flow.z) < 0.9f ? Vec3{0.0f, 0.0f, 1.0f} : Vec3{1.0f, 0.0f, 0.0f};
        along = cross(flow, helper);
    }
    light.velocity = normalized(normalized(along) + outward * 0.1f) * paceOf(light);
    light.swerving = true;
}

void comeBackTo(Meteoroid& swerving, Vec3 flow, float seconds)
{
    constexpr float pullPerSecond = 0.9f;
    const Vec3 way = normalized(swerving.velocity) + flow * (pullPerSecond * seconds);
    swerving.velocity = normalized(way) * paceOf(swerving);
    swerving.swerving = dot(normalized(way), flow) < 0.99f;
}

bool bounceOffSphere(Meteoroid& meteoroid, Vec3 centre, float radius, Vec3 sphereVelocity)
{
    const Vec3 between = meteoroid.position - centre;
    const float distance = length(between);
    const float reach = radius + radiusOf(meteoroid.size);
    if (distance >= reach) {
        return false;
    }
    // From the sphere's centre out towards the meteoroid.
    const Vec3 outward = distance > 1e-6f ? between * (1.0f / distance) : Vec3{0.0f, 0.0f, -1.0f};
    // How fast they close in, seen from the sphere.
    const float coming = -dot(meteoroid.velocity - sphereVelocity, outward);
    if (coming <= 0.0f) {
        return false; // already drawing apart
    }
    if (isHard(meteoroid.size)) {
        return true;
    }
    const Vec3 mirrored = meteoroid.velocity + outward * (2.0f * coming);
    meteoroid.velocity = atSpeedOfSize(meteoroid, mirrored, outward);
    meteoroid.position = centre + outward * reach;
    return true;
}
