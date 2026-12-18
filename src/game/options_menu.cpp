#include "options_menu.h"

#include <array>

namespace {

// Each entry of the menu: its name and the switch it changes, in the order
// they are shown.
struct OptionEntry {
    const char* label;
    bool DebugToggles::*toggle;
};

constexpr std::array<OptionEntry, 11> optionEntries = {{
    {OptionsMenu::boundsSphereLabel, &DebugToggles::boundsSphere},
    {OptionsMenu::centreMarkerLabel, &DebugToggles::centreMarker},
    {OptionsMenu::infoPanelLabel, &DebugToggles::infoPanel},
    {OptionsMenu::distantStarsLabel, &DebugToggles::distantStars},
    {OptionsMenu::sunLabel, &DebugToggles::sun},
    {OptionsMenu::planetsLabel, &DebugToggles::planets},
    {OptionsMenu::shipLabel, &DebugToggles::ship},
    {OptionsMenu::aimLabel, &DebugToggles::aim},
    {OptionsMenu::buoysLabel, &DebugToggles::buoys},
    {OptionsMenu::objectivesLabel, &DebugToggles::objectives},
    {OptionsMenu::windLabel, &DebugToggles::wind},
}};

std::vector<std::string> entryTexts(const DebugToggles& toggles)
{
    std::vector<std::string> texts;
    for (const OptionEntry& entry : optionEntries) {
        texts.push_back(optionEntryText(entry.label, toggles.*entry.toggle));
    }
    return texts;
}

} // namespace

std::string optionEntryText(const char* label, bool on)
{
    return std::string(label) + (on ? ": ON" : ": OFF");
}

OptionsMenu::OptionsMenu(const DebugToggles& toggles)
    : menu_(entryTexts(toggles))
{
}

void OptionsMenu::open(const DebugToggles& toggles)
{
    showToggles(toggles);
    menu_.selectFirst();
}

OptionsChoice OptionsMenu::update(const MenuInput& input, DebugToggles& toggles)
{
    if (input.back) {
        return OptionsChoice::Back;
    }

    const std::optional<std::size_t> chosen = menu_.update(input);
    if (!chosen || *chosen >= optionEntries.size()) {
        return OptionsChoice::None;
    }

    bool& option = toggles.*optionEntries[*chosen].toggle;
    option = !option;
    showToggles(toggles);
    return OptionsChoice::Changed;
}

const Menu& OptionsMenu::menu() const
{
    return menu_;
}

void OptionsMenu::showToggles(const DebugToggles& toggles)
{
    const std::vector<std::string> texts = entryTexts(toggles);
    for (std::size_t i = 0; i < texts.size(); ++i) {
        menu_.setEntry(i, texts[i]);
    }
}
