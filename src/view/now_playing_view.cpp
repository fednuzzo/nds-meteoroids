#include "now_playing_view.h"

#include "raylib.h"

#include <algorithm>

namespace {

// Sizes for a window 720 high; drawn through UiScale (ADR-9).
constexpr int screenMargin = 20;
constexpr int titleFontSize = 20;
constexpr int authorFontSize = 14;
constexpr int gapBetweenLines = 4;
constexpr int gapAfterNote = 12;

// The note, as tall as the two lines of text: a round head at the bottom,
// a stem going up from its right side, a flag at the top of the stem.
constexpr int noteHeadRadius = 6;
constexpr int stemWidth = 2;
constexpr int flagLength = 9;

void drawNote(int left, int top, int height, const UiScale& scale, Color colour)
{
    const float headRadius = static_cast<float>(scale.px(noteHeadRadius));
    const int stem = scale.px(stemWidth);
    const float headX = static_cast<float>(left) + headRadius;
    const float headY = static_cast<float>(top + height) - headRadius;
    DrawCircleV({headX, headY}, headRadius, colour);

    const int stemX = static_cast<int>(headX + headRadius) - stem;
    const int stemTop = top;
    DrawRectangle(stemX, stemTop, stem, static_cast<int>(headY) - stemTop, colour);

    const float flagX = static_cast<float>(stemX + stem);
    const float flagY = static_cast<float>(stemTop);
    const float flag = static_cast<float>(scale.px(flagLength));
    DrawLineEx({flagX, flagY}, {flagX + flag * 0.7f, flagY + flag}, static_cast<float>(stem), colour);
}

} // namespace

void drawNowPlaying(const Track& track, float alpha, const UiScale& scale)
{
    if (alpha <= 0.0f) {
        return;
    }

    const int margin = scale.px(screenMargin);
    const int titleSize = scale.px(titleFontSize);
    const int authorSize = scale.px(authorFontSize);
    const int lineGap = scale.px(gapBetweenLines);

    // The two lines, right-aligned at the margin, the author at the bottom.
    const int right = GetScreenWidth() - margin;
    const int authorY = GetScreenHeight() - margin - authorSize;
    const int titleY = authorY - lineGap - titleSize;
    const int titleWidth = MeasureText(track.title, titleSize);
    const int authorWidth = MeasureText(track.author, authorSize);
    const int textLeft = right - std::max(titleWidth, authorWidth);

    const Color titleColour = Fade(WHITE, alpha);
    const Color authorColour = Fade(LIGHTGRAY, alpha);
    DrawText(track.title, right - titleWidth, titleY, titleSize, titleColour);
    DrawText(track.author, right - authorWidth, authorY, authorSize, authorColour);

    // The note, to the left of the text, as tall as both lines.
    const int noteHeight = authorY + authorSize - titleY;
    const int noteWidth = scale.px(noteHeadRadius * 2 + flagLength);
    const int noteLeft = textLeft - scale.px(gapAfterNote) - noteWidth;
    drawNote(noteLeft, titleY, noteHeight, scale, Fade(YELLOW, alpha));
}
