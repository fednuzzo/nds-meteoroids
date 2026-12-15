#include "screen_flow.h"

Screen nextScreen(Screen current, const ScreenInput& input)
{
    switch (current) {
    case Screen::Title:
        return input.debugChosen ? Screen::Debug : Screen::Title;
    case Screen::Debug:
        return input.backToTitleChosen ? Screen::Title : Screen::Debug;
    }
    return current;
}
