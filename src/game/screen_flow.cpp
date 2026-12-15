#include "screen_flow.h"

Screen nextScreen(Screen current, bool confirmPressed)
{
    if (current == Screen::Title && confirmPressed) {
        return Screen::Playing;
    }
    return current;
}
