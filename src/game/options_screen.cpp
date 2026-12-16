#include "options_screen.h"

#include <utility>

namespace {

// The entries of each level, in the order they are shown.
constexpr std::size_t graphicsIndex = 0;
constexpr std::size_t interfaceIndex = 1;
constexpr std::size_t gameIndex = 2;

constexpr std::size_t difficultyIndex = 0;

constexpr std::size_t fullscreenIndex = 0;
constexpr std::size_t resolutionIndex = 1;

} // namespace

std::string fullscreenEntryText(bool fullscreen)
{
    return optionEntryText(OptionsScreen::fullscreenLabel, fullscreen);
}

std::string resolutionEntryText(int windowWidth, int windowHeight)
{
    return std::string(OptionsScreen::resolutionLabel) + ": "
        + resolutionText({windowWidth, windowHeight});
}

std::string difficultyEntryText(Difficulty difficulty)
{
    return std::string(OptionsScreen::difficultyLabel) + ": " + labelOf(difficulty);
}

OptionsScreen::OptionsScreen(const Settings& settings)
    : main_({graphicsEntry, interfaceEntry, gameEntry})
    , graphics_({fullscreenEntryText(settings.graphics.fullscreen),
          resolutionEntryText(settings.graphics.windowWidth, settings.graphics.windowHeight)})
    , game_({difficultyEntryText(settings.difficulty)})
    , interface_(settings.interfaceOptions)
{
}

void OptionsScreen::open(const Settings& settings, std::vector<Resolution> resolutions)
{
    open_ = true;
    level_ = OptionsLevel::Main;
    main_.selectFirst();
    resolutions_ = std::move(resolutions);
    showSettings(settings);
}

bool OptionsScreen::isOpen() const
{
    return open_;
}

void OptionsScreen::showSettings(const Settings& settings)
{
    graphics_.setEntry(fullscreenIndex, fullscreenEntryText(settings.graphics.fullscreen));
    graphics_.setEntry(resolutionIndex,
        resolutionEntryText(settings.graphics.windowWidth, settings.graphics.windowHeight));
    game_.setEntry(difficultyIndex, difficultyEntryText(settings.difficulty));
    // Showing the interface options puts its selection back on top: do it
    // only while that level is not the one in use.
    if (level_ != OptionsLevel::Interface) {
        interface_.open(settings.interfaceOptions);
    }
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
    case OptionsLevel::Game:
        return gameHeading;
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
    case OptionsLevel::Game:
        return game_;
    case OptionsLevel::Main:
        break;
    }
    return main_;
}

OptionsScreenEvent OptionsScreen::update(const MenuInput& input, Settings& settings)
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
            interface_.open(settings.interfaceOptions);
            level_ = OptionsLevel::Interface;
        } else if (chosen == gameIndex) {
            game_.selectFirst();
            level_ = OptionsLevel::Game;
        }
        return OptionsScreenEvent::None;
    }
    case OptionsLevel::Graphics: {
        if (input.back) {
            level_ = OptionsLevel::Main;
            return OptionsScreenEvent::None;
        }
        GraphicsSettings& graphics = settings.graphics;
        const std::optional<std::size_t> chosen = graphics_.update(input);
        if (chosen == fullscreenIndex) {
            graphics.fullscreen = !graphics.fullscreen;
        } else if (chosen == resolutionIndex) {
            const Resolution next = nextResolution(
                resolutions_, {graphics.windowWidth, graphics.windowHeight});
            graphics.windowWidth = next.width;
            graphics.windowHeight = next.height;
        } else {
            return OptionsScreenEvent::None;
        }
        showSettings(settings);
        return OptionsScreenEvent::Changed;
    }
    case OptionsLevel::Game: {
        if (input.back) {
            level_ = OptionsLevel::Main;
            return OptionsScreenEvent::None;
        }
        if (game_.update(input) != difficultyIndex) {
            return OptionsScreenEvent::None;
        }
        settings.difficulty = next(settings.difficulty);
        showSettings(settings);
        return OptionsScreenEvent::Changed;
    }
    case OptionsLevel::Interface: {
        const OptionsChoice choice = interface_.update(input, settings.interfaceOptions);
        if (choice == OptionsChoice::Back) {
            level_ = OptionsLevel::Main;
        }
        return choice == OptionsChoice::Changed ? OptionsScreenEvent::Changed
                                                : OptionsScreenEvent::None;
    }
    }
    return OptionsScreenEvent::None;
}
