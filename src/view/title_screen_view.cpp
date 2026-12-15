#include "title_screen_view.h"

#include "menu_view.h"

#include "game/ui_scale.h"

#include "raylib.h"

namespace {

// Sizes for a window 720 high; drawn through UiScale (ADR-9).
constexpr int titleFontSize = 96;
constexpr int gapBelowTitle = 40;

constexpr float smallestStarRadius = 0.5f;
constexpr float largestStarRadius = 2.5f;

void drawStars(const Starfield& starfield, const UiScale& scale)
{
    const float halfWidth = static_cast<float>(GetScreenWidth()) / 2.0f;
    const float halfHeight = static_cast<float>(GetScreenHeight()) / 2.0f;

    for (const Star& star : starfield.stars()) {
        const StarInView view = Starfield::inView(star);
        const Vector2 position = {
            halfWidth + view.x * halfWidth,
            halfHeight + view.y * halfHeight,
        };
        const float radius = scale.factor()
            * (smallestStarRadius + view.brightness * (largestStarRadius - smallestStarRadius));
        // Near stars are bigger; each one's light also rises and falls
        // with its own rhythm.
        const float light = view.brightness * twinkleLight(star.twinkle, starfield.elapsedSeconds());
        DrawCircleV(position, radius, Fade(WHITE, light));
    }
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
