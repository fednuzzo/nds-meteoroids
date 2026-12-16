#include "menu_sound.h"

bool menuClicks(const MenuInput& input, bool escCounts)
{
    return input.up || input.down || input.confirm || (escCounts && input.back);
}
