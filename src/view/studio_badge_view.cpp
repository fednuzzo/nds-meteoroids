#include "studio_badge_view.h"

#include "game/studio_badge.h"

#include "raylib.h"

namespace {

Texture2D logo{};

bool hasLogo()
{
    return IsTextureValid(logo);
}

} // namespace

void loadStudioLogo(const std::filesystem::path& file)
{
    if (!FileExists(file.string().c_str())) {
        return;
    }
    logo = LoadTexture(file.string().c_str());
    if (hasLogo()) {
        // The logo is drawn much smaller than its picture: smaller copies of
        // it, made once, keep it smooth at every size.
        GenTextureMipmaps(&logo);
        SetTextureFilter(logo, TEXTURE_FILTER_TRILINEAR);
    }
}

void unloadStudioLogo()
{
    if (hasLogo()) {
        UnloadTexture(logo);
    }
    logo = Texture2D{};
}

void drawStudioBadge(const UiScale& scale)
{
    const float aspect = hasLogo()
        ? static_cast<float>(logo.width) / static_cast<float>(logo.height)
        : 0.0f;
    const StudioBadgeLayout layout = studioBadgeLayout(scale, GetScreenHeight(), aspect);

    if (hasLogo()) {
        const Rectangle whole = {0.0f, 0.0f, static_cast<float>(logo.width),
            static_cast<float>(logo.height)};
        const Rectangle onScreen = {static_cast<float>(layout.logo.x),
            static_cast<float>(layout.logo.y), static_cast<float>(layout.logo.width),
            static_cast<float>(layout.logo.height)};
        DrawTexturePro(logo, whole, onScreen, {0.0f, 0.0f}, 0.0f, WHITE);
    }

    DrawText(studio.name, layout.textLeft, layout.nameTop, layout.nameSize, WHITE);
    DrawText(studio.website, layout.textLeft, layout.websiteTop, layout.websiteSize, LIGHTGRAY);
}
