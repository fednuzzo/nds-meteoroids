#include "pause_menu.h"

namespace {

// The menu's entries, in the order they are shown.
constexpr std::size_t continueIndex = 0;
constexpr std::size_t optionsIndex = 1;
constexpr std::size_t backToTitleIndex = 2;

} // namespace

PauseMenu::PauseMenu()
    : menu_({continueEntry, optionsEntry, backToTitleEntry})
{
}

void PauseMenu::open()
{
    menu_.selectFirst();
    open_ = true;
}

bool PauseMenu::isOpen() const
{
    return open_;
}

PauseChoice PauseMenu::update(const MenuInput& input)
{
    if (!open_) {
        return PauseChoice::None;
    }

    if (input.back) {
        open_ = false;
        return PauseChoice::Continue;
    }

    const std::optional<std::size_t> chosen = menu_.update(input);
    if (chosen == continueIndex) {
        open_ = false;
        return PauseChoice::Continue;
    }
    if (chosen == optionsIndex) {
        return PauseChoice::OpenOptions;
    }
    if (chosen == backToTitleIndex) {
        open_ = false;
        return PauseChoice::BackToTitle;
    }
    return PauseChoice::None;
}

const Menu& PauseMenu::menu() const
{
    return menu_;
}
