#include "victory_sound.h"

bool isVictoryScreen(Screen screen)
{
    return screen == Screen::Debriefing;
}

bool VictoryJingle::update(Screen screen, float seconds)
{
    const bool opened = isVictoryScreen(screen) && screen != previous_;
    previous_ = screen;
    if (opened) {
        leftSeconds_ = victory_sound::seconds;
        return true;
    }
    if (!isVictoryScreen(screen)) {
        leftSeconds_ = 0.0f; // leaving the screen, the music comes back
    } else if (leftSeconds_ > 0.0f) {
        leftSeconds_ -= seconds;
    }
    return false;
}

bool VictoryJingle::holdsMusic() const
{
    return leftSeconds_ > 0.0f;
}

void VictoryJingle::finish()
{
    leftSeconds_ = 0.0f;
}
