#include "sun_view.h"

#include "star_glow.h"

namespace {

// The halos round the sun: how wide each one is, as many times the sun's
// radius, and how bright it is at its heart.
constexpr float innerGlowReach = 5.0f;
constexpr float innerGlowStrength = 0.9f;
constexpr float outerGlowReach = 16.0f;
constexpr float outerGlowStrength = 0.35f;

// The halos lean a little more to yellow than the sun's own light.
constexpr StarTint glowTint{1.0f, 0.88f, 0.65f};

unsigned char channel(float value)
{
    return static_cast<unsigned char>(255.0f * (value > 1.0f ? 1.0f : value));
}

} // namespace

void drawSun(const SceneLight& light, float radius, const Camera3D& camera)
{
    const Vector3 position = {light.sunPosition.x, light.sunPosition.y, light.sunPosition.z};
    const Color colour = {channel(light.sunColour.red), channel(light.sunColour.green),
        channel(light.sunColour.blue), 255};
    DrawSphereEx(position, radius, 16, 16, colour);

    beginStarGlows();
    drawStarGlow3D(camera, position, 2.0f * radius * outerGlowReach, glowTint, outerGlowStrength);
    drawStarGlow3D(camera, position, 2.0f * radius * innerGlowReach, glowTint, innerGlowStrength);
    endStarGlows();
}
