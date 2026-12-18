#include "now_playing.h"

const Track& trackFor(Screen screen)
{
    switch (screen) {
    case Screen::Title:
    case Screen::ChooseMap:
    case Screen::ChooseDifficulty:
    case Screen::Briefing:
    case Screen::Debriefing:
        return titleTrack;
    case Screen::Mission:
    case Screen::Debug:
        return inGameTrack;
    }
    return titleTrack;
}

void NowPlayingBanner::show()
{
    elapsedSeconds_ = 0.0f;
}

void NowPlayingBanner::update(float seconds)
{
    if (isVisible()) {
        elapsedSeconds_ += seconds;
    }
}

float NowPlayingBanner::alpha() const
{
    if (elapsedSeconds_ <= shownSeconds) {
        return 1.0f;
    }
    const float fading = (elapsedSeconds_ - shownSeconds) / fadeSeconds;
    return fading >= 1.0f ? 0.0f : 1.0f - fading;
}

bool NowPlayingBanner::isVisible() const
{
    return elapsedSeconds_ < shownSeconds + fadeSeconds;
}

bool trackStartedAgain(float previousSeconds, float currentSeconds)
{
    return currentSeconds < previousSeconds;
}
