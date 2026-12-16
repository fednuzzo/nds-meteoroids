#include "mission_notice_view.h"

#include "game/buoy.h"

#include "raylib.h"

#include <algorithm>

namespace {

// The yellow of the objective's name and of the indicators to reach.
Color noticeYellow(float opacity)
{
    auto level = [](float channel) { return static_cast<unsigned char>(255.0f * channel); };
    return {level(buoy::waiting.red), level(buoy::waiting.green), level(buoy::waiting.blue),
        level(opacity)};
}

} // namespace

void drawMissionNotice(const MissionNotice& notice, ScreenPoint reticle, ScreenPoint panel,
    const UiScale& scale)
{
    namespace look = mission_notice;
    const ScreenPoint writing{reticle.x, reticle.y - static_cast<float>(scale.px(look::aboveReticle))};

    switch (notice.phase()) {
    case NoticePhase::Hidden:
        return;
    case NoticePhase::Writing: {
        const int size = scale.px(look::fontSize);
        const int width = MeasureText(look::text, size);
        const int x = static_cast<int>(writing.x) - width / 2;
        const int y = static_cast<int>(writing.y) - size / 2;
        // A dark shadow under it, so it reads against a bright sky.
        const int shadow = std::max(1, scale.px(2));
        DrawText(look::text, x + shadow, y + shadow, size, Fade(BLACK, 0.6f * notice.textOpacity()));
        DrawText(look::text, x, y, size, noticeYellow(notice.textOpacity()));
        return;
    }
    case NoticePhase::Flying: {
        const ScreenPoint at = noticeBallAt(writing, panel, notice.flight());
        const auto radius = static_cast<float>(scale.px(look::ballRadius));
        // A soft halo, then the ball, with a bright middle.
        DrawCircleV({at.x, at.y}, radius * 2.5f, noticeYellow(0.15f));
        DrawCircleV({at.x, at.y}, radius * 1.6f, noticeYellow(0.3f));
        DrawCircleV({at.x, at.y}, radius, noticeYellow(1.0f));
        DrawCircleV({at.x, at.y}, radius * 0.45f, Fade(WHITE, 0.9f));
        return;
    }
    }
}
