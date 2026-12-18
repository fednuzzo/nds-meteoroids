#include "space_map.h"

#include "mission.h"

namespace {

// Puts the sun and the stars of a map of defence beyond its world's
// horizon, looking as large as in the other maps.
void setSkyBeyondWorld(SpaceMap& map)
{
    const SpaceMap usual;
    const float horizon = horizonDistance(*map.world);
    map.sunDistance = 1.4f * horizon;
    map.sunRadius = usual.sunRadius * map.sunDistance / usual.sunDistance;
    map.distantStarRadius = 1.6f * horizon;
    map.farthestDrawn = 2.0f * horizon;
}

} // namespace

SpaceMap debugMap()
{
    SpaceMap map;
    map.name = "Test";
    const Vec3 centre = map.defence.centre;
    // The player starts looking towards -Z: left is -X, right +X, up +Y,
    // and behind +Z.
    const float d = debug_map::buoyDistance;
    map.buoys = {
        centre + Vec3{-d, 0.0f, 0.0f},
        centre + Vec3{d, 0.0f, 0.0f},
        centre + Vec3{0.0f, d, 0.0f},
        centre + Vec3{0.0f, 0.0f, d},
    };
    // Ahead (W), then to the side (A/D), then higher up (E/Q).
    map.rings = tutorialRings(centre);
    // To the left of the rings, well apart, nearer to farther.
    map.aliens = tutorialAliens(centre);
    map.bonuses = {Bonus{BonusKind::ShieldRecharge, centre + Vec3{0.0f, -6.0f, -14.0f}}};
    return map;
}

SpaceMap tutorialMap()
{
    SpaceMap map;
    map.name = "Tutorial";
    return map;
}

SpaceMap moonDefenceMap()
{
    SpaceMap map;
    map.name = "Luna (difesa)";
    DefendedWorld moon;
    moon.name = "Luna";
    moon.radiusKm = 1738.0f;
    map.world = moon;
    // From high on the left down to the right, away from the sun. The Moon
    // lies below and ahead: steep enough for all of them to fall on it.
    DefenceCorridor corridor;
    corridor.centre = map.defence.centre;
    corridor.flow = normalized(Vec3{0.545f, -0.839f, 0.0f});
    map.corridor = corridor;
    map.skyPlanets = {SkyPlanet{PlanetKind::Earth, {-0.28f, 0.10f, -1.0f}, 7.0f, 2027}};
    map.sunTowards = {0.69f, 0.64f, -0.34f};
    setSkyBeyondWorld(map);
    return map;
}

std::vector<SpaceMap> debugMaps()
{
    return {debugMap(), moonDefenceMap()};
}
