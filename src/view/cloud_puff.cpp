#include "cloud_puff.h"

#include "game/noise.h"
#include "game/vec3.h"

#include "rlgl.h"

#include <algorithm>
#include <cmath>

namespace {

// The puff's picture, in pixels; it is stretched to each puff's size.
constexpr int puffPictureSize = 128;
// The noise that frays the puff's edge, always the same.
constexpr unsigned int puffSeed = 41;
constexpr float puffNoiseFrequency = 3.0f;
constexpr int puffNoiseOctaves = 4;

Texture2D puffPicture{};

} // namespace

void loadCloudPuff()
{
    // Nearly even in the middle, fading towards the edge; the noise thins
    // it here and there, so the edge is ragged like smoke.
    const Noise noise(puffSeed);
    Image image = GenImageColor(puffPictureSize, puffPictureSize, BLANK);
    const float half = static_cast<float>(puffPictureSize) / 2.0f;
    for (int y = 0; y < puffPictureSize; ++y) {
        for (int x = 0; x < puffPictureSize; ++x) {
            const float dx = (static_cast<float>(x) + 0.5f - half) / half;
            const float dy = (static_cast<float>(y) + 0.5f - half) / half;
            const float distance = std::sqrt(dx * dx + dy * dy);
            const float wisps = noise.fractal(Vec3{dx, dy, 0.0f} * puffNoiseFrequency, puffNoiseOctaves);
            const float edge = std::clamp(1.0f - distance + 0.35f * wisps, 0.0f, 1.0f);
            const float fade = edge * edge * (3.0f - 2.0f * edge); // smooth
            const auto alpha = static_cast<unsigned char>(255.0f * fade);
            ImageDrawPixel(&image, x, y, {255, 255, 255, alpha});
        }
    }
    puffPicture = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(puffPicture, TEXTURE_FILTER_BILINEAR);
}

void unloadCloudPuff()
{
    UnloadTexture(puffPicture);
    puffPicture = Texture2D{};
}

void beginCloudPuffs()
{
    // Puffs cover what is behind them, partly. They write nothing into the
    // depth of the 3D scene, so one puff never cuts a hole in another.
    BeginBlendMode(BLEND_ALPHA);
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
}

void endCloudPuffs()
{
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    EndBlendMode();
}

void drawCloudPuff3D(const Camera3D& camera, Vector3 position, float size, float turnDegrees,
    Color colour)
{
    const float side = static_cast<float>(puffPictureSize);
    const Rectangle whole = {0.0f, 0.0f, side, side};
    DrawBillboardPro(camera, puffPicture, whole, position, camera.up, {size, size},
        {size / 2.0f, size / 2.0f}, turnDegrees, colour);
}
