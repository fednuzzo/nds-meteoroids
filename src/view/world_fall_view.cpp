#include "world_fall_view.h"

#include "star_glow.h"

#include "game/sun_fire.h"

#include <algorithm>
#include <cmath>

namespace {

// However far it has fallen, the fire never looks smaller than this, as a
// share of its distance: the eye can follow it down to the ground.
constexpr float smallestLook = 0.02f;

void drawPuffs(const std::vector<FirePuff>& puffs, float smallest, const Camera3D& camera)
{
    const Vec3 eye{camera.position.x, camera.position.y, camera.position.z};
    for (const FirePuff& puff : puffs) {
        const Rgb colour = fireColour(puff.heat);
        const float size = std::max(puff.size, smallest * length(puff.at - eye));
        drawStarGlow3D(camera, {puff.at.x, puff.at.y, puff.at.z}, size,
            StarTint{std::min(1.0f, colour.red), std::min(1.0f, colour.green),
                std::min(1.0f, colour.blue)},
            std::clamp(puff.strength, 0.0f, 1.0f));
    }
}

} // namespace

void drawWorldFalls(const std::vector<Meteoroid>& meteoroids,
    const std::vector<WorldImpact>& impacts, const Camera3D& camera)
{
    beginStarGlows();
    for (const Meteoroid& meteoroid : meteoroids) {
        if (meteoroid.fall) {
            drawPuffs(fireTrail(*meteoroid.fall, radiusOf(meteoroid.size), meteoroid.seed),
                smallestLook, camera);
        }
    }
    for (const WorldImpact& impact : impacts) {
        drawPuffs(impactFire(impact), 0.0f, camera);
    }
    endStarGlows();
}
