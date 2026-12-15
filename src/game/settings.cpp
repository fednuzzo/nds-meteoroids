#include "settings.h"

#include <nlohmann/json.hpp>

#include <array>
#include <fstream>
#include <iterator>

namespace {

// Each setting: its name in the file and the switch it stands for.
struct SettingKey {
    const char* name;
    bool DebugToggles::*toggle;
};

constexpr std::array<SettingKey, 4> settingKeys = {{
    {"sfera_dei_confini", &DebugToggles::boundsSphere},
    {"riferimento_al_centro", &DebugToggles::centreMarker},
    {"pannello_informazioni", &DebugToggles::infoPanel},
    {"stelle_lontane", &DebugToggles::distantStars},
}};

} // namespace

std::string settingsToJson(const DebugToggles& settings)
{
    nlohmann::ordered_json json = nlohmann::ordered_json::object();
    for (const SettingKey& key : settingKeys) {
        json[key.name] = settings.*key.toggle;
    }
    return json.dump(2) + "\n";
}

DebugToggles settingsFromJson(std::string_view text)
{
    DebugToggles settings; // the defaults, for whatever the text lacks

    // Not JSON at all: no exception, just a "discarded" value.
    const nlohmann::json json = nlohmann::json::parse(text, nullptr, false);
    if (!json.is_object()) {
        return settings;
    }

    for (const SettingKey& key : settingKeys) {
        const auto found = json.find(key.name);
        if (found != json.end() && found->is_boolean()) {
            settings.*key.toggle = found->get<bool>();
        }
    }
    return settings;
}

DebugToggles loadSettings(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file) {
        return DebugToggles{};
    }
    const std::string text{std::istreambuf_iterator<char>(file), {}};
    return settingsFromJson(text);
}

bool saveSettings(const std::filesystem::path& path, const DebugToggles& settings)
{
    std::ofstream file(path, std::ios::trunc);
    file << settingsToJson(settings);
    return static_cast<bool>(file);
}
