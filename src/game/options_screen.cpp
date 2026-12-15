#include "options_screen.h"

namespace {

// The first level's entries, in the order they are shown.
constexpr std::size_t graphicsIndex = 0;
constexpr std::size_t interfaceIndex = 1;

} // namespace

OptionsScreen::OptionsScreen(const DebugToggles& toggles)
    : main_({graphicsEntry, interfaceEntry})
    , graphics_({comingSoonEntry})
    , interface_(toggles)
{
}

void OptionsScreen::open(const DebugToggles& toggles)
{
    open_ = true;
    level_ = OptionsLevel::Main;
    main_.selectFirst();
    interface_.open(toggles);
}

bool OptionsScreen::isOpen() const
{
    return open_;
}

OptionsLevel OptionsScreen::level() const
{
    return level_;
}

const char* OptionsScreen::heading() const
{
    switch (level_) {
    case OptionsLevel::Graphics:
        return graphicsHeading;
    case OptionsLevel::Interface:
        return interfaceHeading;
    case OptionsLevel::Main:
        break;
    }
    return mainHeading;
}

const Menu& OptionsScreen::menu() const
{
    switch (level_) {
    case OptionsLevel::Graphics:
        return graphics_;
    case OptionsLevel::Interface:
        return interface_.menu();
    case OptionsLevel::Main:
        break;
    }
    return main_;
}

OptionsScreenEvent OptionsScreen::update(const MenuInput& input, DebugToggles& toggles)
{
    if (!open_) {
        return OptionsScreenEvent::None;
    }

    switch (level_) {
    case OptionsLevel::Main: {
        if (input.back) {
            open_ = false;
            return OptionsScreenEvent::Closed;
        }
        const std::optional<std::size_t> chosen = main_.update(input);
        if (chosen == graphicsIndex) {
            graphics_.selectFirst();
            level_ = OptionsLevel::Graphics;
        } else if (chosen == interfaceIndex) {
            interface_.open(toggles);
            level_ = OptionsLevel::Interface;
        }
        return OptionsScreenEvent::None;
    }
    case OptionsLevel::Graphics:
        // Its only entry says the graphics options are coming: Enter on it
        // does nothing.
        if (input.back) {
            level_ = OptionsLevel::Main;
        } else {
            graphics_.update(input);
        }
        return OptionsScreenEvent::None;
    case OptionsLevel::Interface: {
        const OptionsChoice choice = interface_.update(input, toggles);
        if (choice == OptionsChoice::Back) {
            level_ = OptionsLevel::Main;
        }
        return choice == OptionsChoice::Changed ? OptionsScreenEvent::Changed
                                                : OptionsScreenEvent::None;
    }
    }
    return OptionsScreenEvent::None;
}
