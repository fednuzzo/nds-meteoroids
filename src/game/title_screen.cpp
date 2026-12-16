#include "title_screen.h"

namespace {

// The menu's entries, in the order they are shown.
constexpr std::size_t newCampaignIndex = 0;
constexpr std::size_t debugIndex = 1;
constexpr std::size_t optionsIndex = 2;
constexpr std::size_t quitIndex = 3;

} // namespace

TitleScreen::TitleScreen(unsigned int seed)
    : menu_({newCampaignEntry, debugEntry, optionsEntry, quitEntry})
    , starfield_(starCount, seed)
{
}

TitleChoice TitleScreen::update(float seconds, const MenuInput& input)
{
    starfield_.update(seconds);

    const std::optional<std::size_t> chosen = menu_.update(input);
    if (chosen == newCampaignIndex) {
        return TitleChoice::NewCampaign;
    }
    if (chosen == debugIndex) {
        return TitleChoice::OpenDebug;
    }
    if (chosen == optionsIndex) {
        return TitleChoice::OpenOptions;
    }
    if (chosen == quitIndex) {
        return TitleChoice::Quit;
    }
    return TitleChoice::None;
}

const Menu& TitleScreen::menu() const
{
    return menu_;
}

const Starfield& TitleScreen::starfield() const
{
    return starfield_;
}
