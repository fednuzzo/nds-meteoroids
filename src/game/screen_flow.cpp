#include "screen_flow.h"

Screen nextScreen(Screen current, const ScreenInput& input)
{
    switch (current) {
    case Screen::Title:
        return input.confirmPressed ? Screen::Debug : Screen::Title;
    case Screen::Debug:
        return input.backPressed ? Screen::Title : Screen::Debug;
    }
    return current;
}
