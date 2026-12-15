#include "options_view.h"

#include "menu_view.h"

void drawOptionsScreen(const OptionsScreen& options, const UiScale& scale)
{
    if (options.isOpen()) {
        drawMenuWithHeading(options.heading(), options.menu(), scale);
    }
}
