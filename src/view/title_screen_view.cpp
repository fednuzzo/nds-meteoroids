#include "title_screen_view.h"

#include "raylib.h"

namespace {

constexpr int titleFontSize = 96;
constexpr int promptFontSize = 28;
constexpr int gapBelowTitle = 40;

constexpr float smallestStarRadius = 0.5f;
constexpr float largestStarRadius = 2.5f;

void drawStars(const Starfield& starfield)
{
    const float halfWidth = static_cast<float>(GetScreenWidth()) / 2.0f;
    const float halfHeight = static_cast<float>(GetScreenHeight()) / 2.0f;

    for (const Star& star : starfield.stars()) {
        const StarInView view = Starfield::inView(star);
        const Vector2 position = {
            halfWidth + view.x * halfWidth,
            halfHeight + view.y * halfHeight,
        };
        const float radius = smallestStarRadius
            + view.brightness * (largestStarRadius - smallestStarRadius);
        DrawCircleV(position, radius, Fade(WHITE, view.brightness));
    }
}

void drawCentredText(const char* text, int fontSize, int y)
{
    const int x = (GetScreenWidth() - MeasureText(text, fontSize)) / 2;
    DrawText(text, x, y, fontSize, WHITE);
}

} // namespace

void drawTitleScreen(const TitleScreen& titleScreen)
{
    ClearBackground(BLACK);
    drawStars(titleScreen.starfield());

    const int titleY = GetScreenHeight() / 2 - titleFontSize;
    drawCentredText(TitleScreen::titleText, titleFontSize, titleY);

    if (titleScreen.isPromptVisible()) {
        const int promptY = titleY + titleFontSize + gapBelowTitle;
        drawCentredText(TitleScreen::promptText, promptFontSize, promptY);
    }
}
