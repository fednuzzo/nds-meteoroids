#include "title_screen.h"

#include <cmath>

TitleScreen::TitleScreen(unsigned int seed)
    : starfield_(starCount, seed)
{
}

void TitleScreen::update(float seconds)
{
    elapsedSeconds_ += seconds;
    starfield_.update(seconds);
}

bool TitleScreen::isPromptVisible() const
{
    const float blinkPeriod = promptShownSeconds + promptHiddenSeconds;
    const float timeInPeriod = std::fmod(elapsedSeconds_, blinkPeriod);
    return timeInPeriod < promptShownSeconds;
}

const Starfield& TitleScreen::starfield() const
{
    return starfield_;
}
