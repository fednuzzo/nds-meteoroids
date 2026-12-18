#include "space_map.h"

#include "mission.h"

SpaceMap debugMap()
{
    SpaceMap map;
    map.name = "Debug";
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
