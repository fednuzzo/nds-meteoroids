#include "sun_view.h"

#include "star_glow.h"

#include "game/noise.h"
#include "game/sun_fire.h"

#include <algorithm>
#include <cmath>

namespace {

// The pictures, in pixels; each is stretched to the size it is drawn at.
constexpr int firePictureSize = 640;
constexpr int heartPictureSize = 128;
constexpr int rayPictureSize = 512;

// The flames and the heart, as bright as they are drawn.
constexpr float fireStrength = 1.0f;
constexpr Color heartColour{255, 250, 235, 255};

// The halos round the sun: how wide each one is, as many times the sun's
// radius, and how bright it is at its heart.
constexpr float innerGlowReach = 4.0f;
constexpr float innerGlowStrength = 0.8f;
constexpr float outerGlowReach = 16.0f;
constexpr float outerGlowStrength = 0.35f;
constexpr StarTint innerGlowTint{1.0f, 0.72f, 0.38f};
constexpr StarTint outerGlowTint{1.0f, 0.82f, 0.58f};

// The glare at its strongest: the light over the whole screen, the one
// gathered round the sun, and its rays, their reach as a share of the
// screen's height. Kept low enough to see through.
constexpr float veilStrength = 0.16f;
constexpr float bloomStrength = 0.75f;
constexpr float bloomReach = 0.95f;
constexpr float rayStrength = 0.6f;
constexpr float rayReach = 0.85f;
constexpr StarTint glareTint{1.0f, 0.93f, 0.80f};

Texture2D firePicture{};
Texture2D heartPicture{};
Texture2D rayPicture{};

unsigned char channel(float value)
{
    return static_cast<unsigned char>(255.0f * std::clamp(value, 0.0f, 1.0f));
}

// A picture `size` pixels wide whose colour at each point is what `colourAt`
// says, for a point given from its middle, from -1 to 1 across.
template <typename ColourAt>
Texture2D makePicture(int size, ColourAt colourAt)
{
    Image image = GenImageColor(size, size, BLACK);
    const float half = static_cast<float>(size) / 2.0f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const Rgb colour = colourAt((static_cast<float>(x) + 0.5f - half) / half,
                (static_cast<float>(y) + 0.5f - half) / half);
            ImageDrawPixel(&image, x, y,
                {channel(colour.red), channel(colour.green), channel(colour.blue), 255});
        }
    }
    Texture2D picture = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&picture);
    SetTextureFilter(picture, TEXTURE_FILTER_TRILINEAR);
    return picture;
}

// The whole of `picture`, as it is or flipped left to right.
Rectangle wholeOf(const Texture2D& picture, bool flipped = false)
{
    const auto side = static_cast<float>(picture.width);
    return {0.0f, 0.0f, flipped ? -side : side, side};
}

Color grey(float light)
{
    const unsigned char level = channel(light);
    return {level, level, level, 255};
}

} // namespace

void loadSun()
{
    const SunFire fire;
    firePicture = makePicture(firePictureSize, [&fire](float x, float y) {
        return fireColour(fire.heatAt(x * sun_fire::reach, y * sun_fire::reach));
    });
    heartPicture = makePicture(heartPictureSize, [](float x, float y) {
        const float light = heartAt(std::sqrt(x * x + y * y) * sun_fire::heartGone);
        return Rgb{light, light, light};
    });
    // The rays: uneven spokes, thin and many, dying away from the middle.
    const Noise noise(sun_fire::seed + 1u);
    rayPicture = makePicture(rayPictureSize, [&noise](float x, float y) {
        const float distance = std::sqrt(x * x + y * y);
        if (distance >= 1.0f || distance < 1e-4f) {
            return Rgb{};
        }
        const Vec3 round{x / distance * 4.5f, y / distance * 4.5f, 0.0f};
        const float spoke = std::clamp(0.5f + 1.4f * noise.fractal(round, 3), 0.0f, 1.0f);
        const float fade = (1.0f - distance) * (1.0f - distance);
        const float light = spoke * spoke * spoke * fade * std::min(1.0f, distance * 8.0f);
        return Rgb{light, 0.90f * light, 0.72f * light};
    });
}

void unloadSun()
{
    for (Texture2D* picture : {&firePicture, &heartPicture, &rayPicture}) {
        UnloadTexture(*picture);
        *picture = Texture2D{};
    }
}

void drawSun(const SceneLight& light, float radius, float seconds, const Camera3D& camera)
{
    const Vector3 position = {light.sunPosition.x, light.sunPosition.y, light.sunPosition.z};

    // All of it is light added to what is behind, so nothing has an edge.
    beginStarGlows();
    drawStarGlow3D(camera, position, 2.0f * radius * outerGlowReach, outerGlowTint, outerGlowStrength);
    drawStarGlow3D(camera, position, 2.0f * radius * innerGlowReach, innerGlowTint, innerGlowStrength);
    for (const FireLayer& layer : fireLayers(seconds)) {
        const float size = 2.0f * radius * sun_fire::reach * layer.size;
        DrawBillboardPro(camera, firePicture, wholeOf(firePicture, layer.flipped), position, camera.up,
            {size, size}, {size / 2.0f, size / 2.0f}, layer.turnDegrees,
            grey(fireStrength * layer.strength));
    }
    const float heart = 2.0f * radius * sun_fire::heartGone;
    DrawBillboardPro(camera, heartPicture, wholeOf(heartPicture), position, camera.up, {heart, heart},
        {heart / 2.0f, heart / 2.0f}, 0.0f, heartColour);
    endStarGlows();
}

void drawSunGlare(const SceneLight& light, float strength, const Camera3D& camera)
{
    if (strength <= 0.001f) {
        return;
    }
    const Vector2 sun = GetWorldToScreen(
        {light.sunPosition.x, light.sunPosition.y, light.sunPosition.z}, camera);
    const auto width = static_cast<float>(GetScreenWidth());
    const auto height = static_cast<float>(GetScreenHeight());

    BeginBlendMode(BLEND_ADDITIVE);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), starColour(glareTint, veilStrength * strength));
    drawStarGlow(sun, bloomReach * height, glareTint, bloomStrength * strength);
    // The rays reach farther as the glare grows, and turn a little as the
    // sun crosses the view, as they do in the eye.
    const float reach = rayReach * height * (0.5f + 0.5f * strength);
    const float turn = 25.0f * (sun.x - width / 2.0f) / height;
    DrawTexturePro(rayPicture, wholeOf(rayPicture), {sun.x, sun.y, 2.0f * reach, 2.0f * reach},
        {reach, reach}, turn, grey(rayStrength * strength));
    EndBlendMode();
}
