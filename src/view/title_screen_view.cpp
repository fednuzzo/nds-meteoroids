#include "title_screen_view.h"

#include "menu_view.h"
#include "star_glow.h"

#include "game/ui_scale.h"

#include "raylib.h"

#include <vector>

namespace {

// Sizes for a window 720 high; drawn through UiScale (ADR-9).
constexpr int titleFontSize = 96;
constexpr int gapBelowTitle = 40;

constexpr float smallestStarRadius = 0.5f;
constexpr float largestStarRadius = 2.5f;

// The halo round each star: how far it reaches, as many times the star's
// own radius, and how bright it is at its heart compared with the star.
constexpr float glowReach = 4.0f;
constexpr float glowStrength = 0.8f;

void drawStars(const Starfield& starfield, const UiScale& scale)
{
    const float halfWidth = static_cast<float>(GetScreenWidth()) / 2.0f;
    const float halfHeight = static_cast<float>(GetScreenHeight()) / 2.0f;

    // Where, how big and how bright each star is in this frame. Near stars
    // are bigger; each one's light also rises and falls with its own rhythm.
    struct Seen {
        Vector2 position;
        float radius;
        float light;
        StarTint tint;
    };
    std::vector<Seen> seen;
    seen.reserve(starfield.stars().size());
    for (const Star& star : starfield.stars()) {
        const StarInView view = Starfield::inView(star);
        const Vector2 position = {
            halfWidth + view.x * halfWidth,
            halfHeight + view.y * halfHeight,
        };
        const float radius = scale.factor()
            * (smallestStarRadius + view.brightness * (largestStarRadius - smallestStarRadius));
        const float light = view.brightness * twinkleLight(star.twinkle, starfield.elapsedSeconds());
        seen.push_back({position, radius, light, star.tint});
    }

    for (const Seen& star : seen) {
        DrawCircleV(star.position, star.radius, starColour(star.tint, star.light));
    }

    // Then the halos, over the stars, which soften their edges.
    beginStarGlows();
    for (const Seen& star : seen) {
        drawStarGlow(star.position, glowReach * star.radius, star.tint, glowStrength * star.light);
    }
    endStarGlows();
}

void drawCentredText(const char* text, int fontSize, int y)
{
    const int x = (GetScreenWidth() - MeasureText(text, fontSize)) / 2;
    DrawText(text, x, y, fontSize, WHITE);
}

} // namespace

void drawTitleScreen(const TitleScreen& titleScreen, bool showTitleAndMenu)
{
    const UiScale scale(GetScreenHeight());

    ClearBackground(BLACK);
    drawStars(titleScreen.starfield(), scale);
    if (!showTitleAndMenu) {
        return;
    }

    const int fontSize = scale.px(titleFontSize);
    const int titleY = GetScreenHeight() / 2 - fontSize;
    drawCentredText(TitleScreen::titleText, fontSize, titleY);

    const int menuTop = titleY + fontSize + scale.px(gapBelowTitle);
    drawMenu(titleScreen.menu(), GetScreenWidth() / 2, menuTop, scale);
}
