#include "mission_notice.h"

#include <algorithm>

void MissionNotice::start()
{
    running_ = true;
    seconds_ = 0.0f;
}

void MissionNotice::update(float seconds)
{
    if (!running_) {
        return;
    }
    seconds_ += seconds;
    if (seconds_ >= mission_notice::showSeconds + mission_notice::flySeconds) {
        stop();
    }
}

void MissionNotice::stop()
{
    running_ = false;
    seconds_ = 0.0f;
}

NoticePhase MissionNotice::phase() const
{
    if (!running_) {
        return NoticePhase::Hidden;
    }
    return seconds_ < mission_notice::showSeconds ? NoticePhase::Writing : NoticePhase::Flying;
}

float MissionNotice::textOpacity() const
{
    if (phase() != NoticePhase::Writing) {
        return 0.0f;
    }
    return std::clamp(seconds_ / mission_notice::fadeInSeconds, 0.0f, 1.0f);
}

float MissionNotice::flight() const
{
    if (phase() != NoticePhase::Flying) {
        return 0.0f;
    }
    const float share = std::clamp(
        (seconds_ - mission_notice::showSeconds) / mission_notice::flySeconds, 0.0f, 1.0f);
    // Slow at both ends, quickest halfway.
    return share * share * (3.0f - 2.0f * share);
}

ScreenPoint noticeBallAt(ScreenPoint from, ScreenPoint to, float flight)
{
    return {from.x + (to.x - from.x) * flight, from.y + (to.y - from.y) * flight};
}
