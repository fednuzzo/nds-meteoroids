#include "star_glow.h"

#include "rlgl.h"

#include <cmath>

namespace {

// The halo's picture, in pixels; it is stretched to each halo's size.
constexpr int glowPictureSize = 64;

Texture2D glowPicture{};

} // namespace

void loadStarGlow()
{
    // A white disc whose light falls off with the square of the distance
    // from its centre: bright and soft at the heart, nothing at the edge.
    Image image = GenImageColor(glowPictureSize, glowPictureSize, BLANK);
    const float half = static_cast<float>(glowPictureSize) / 2.0f;
    for (int y = 0; y < glowPictureSize; ++y) {
        for (int x = 0; x < glowPictureSize; ++x) {
            const float dx = (static_cast<float>(x) + 0.5f - half) / half;
            const float dy = (static_cast<float>(y) + 0.5f - half) / half;
            const float distance = dx * dx + dy * dy < 1.0f ? std::sqrt(dx * dx + dy * dy) : 1.0f;
            const float fade = (1.0f - distance) * (1.0f - distance);
            const auto alpha = static_cast<unsigned char>(255.0f * fade);
            ImageDrawPixel(&image, x, y, {255, 255, 255, alpha});
        }
    }
    glowPicture = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(glowPicture, TEXTURE_FILTER_BILINEAR);
}

void unloadStarGlow()
{
    UnloadTexture(glowPicture);
    glowPicture = Texture2D{};
}

void beginStarGlows()
{
    // Halos add their light to what is behind them. They write nothing into
    // the depth of the 3D scene, so a halo never cuts a hole in another one.
    BeginBlendMode(BLEND_ADDITIVE);
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
}

void endStarGlows()
{
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    EndBlendMode();
}

Color starColour(const StarTint& tint, float light)
{
    auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
    return {level(tint.red), level(tint.green), level(tint.blue), level(light)};
}

void drawStarGlow(Vector2 centre, float radius, const StarTint& tint, float light)
{
    const float side = static_cast<float>(glowPictureSize);
    const Rectangle whole = {0.0f, 0.0f, side, side};
    const Rectangle onScreen = {centre.x, centre.y, 2.0f * radius, 2.0f * radius};
    DrawTexturePro(glowPicture, whole, onScreen, {radius, radius}, 0.0f, starColour(tint, light));
}

void drawStarGlow3D(const Camera3D& camera, Vector3 position, float size,
    const StarTint& tint, float light)
{
    // Square to the eye wherever it looks: raylib's plain billboard stands
    // upright in the scene, and would look squashed from above.
    const auto width = static_cast<float>(glowPicture.width);
    const auto height = static_cast<float>(glowPicture.height);
    DrawBillboardPro(camera, glowPicture, {0.0f, 0.0f, width, height}, position, camera.up,
        {size, size}, {size / 2.0f, size / 2.0f}, 0.0f, starColour(tint, light));
}
