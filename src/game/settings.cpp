#include "settings.h"

#include "ui_scale.h"

#include <nlohmann/json.hpp>

#include <array>
#include <fstream>
#include <iterator>

namespace {

// Each interface option: its name in the file and the switch it stands for.
struct SettingKey {
    const char* name;
    bool DebugToggles::*toggle;
};

constexpr std::array<SettingKey, 11> settingKeys = {{
    {"sfera_dei_confini", &DebugToggles::boundsSphere},
    {"riferimento_al_centro", &DebugToggles::centreMarker},
    {"pannello_informazioni", &DebugToggles::infoPanel},
    {"stelle_lontane", &DebugToggles::distantStars},
    {"sole", &DebugToggles::sun},
    {"pianeti", &DebugToggles::planets},
    {"navetta", &DebugToggles::ship},
    {"mirino", &DebugToggles::aim},
    {"boe", &DebugToggles::buoys},
    {"obiettivi", &DebugToggles::objectives},
    {"vento", &DebugToggles::wind},
}};

// The graphics settings' names in the file.
constexpr const char* fullscreenKey = "schermo_intero";
constexpr const char* windowWidthKey = "finestra_larghezza";
constexpr const char* windowHeightKey = "finestra_altezza";
// The game's settings.
constexpr const char* difficultyKey = "difficolta";

} // namespace

std::string settingsToJson(const Settings& settings)
{
    nlohmann::ordered_json json = nlohmann::ordered_json::object();
    for (const SettingKey& key : settingKeys) {
        json[key.name] = settings.interfaceOptions.*key.toggle;
    }
    json[fullscreenKey] = settings.graphics.fullscreen;
    json[windowWidthKey] = settings.graphics.windowWidth;
    json[windowHeightKey] = settings.graphics.windowHeight;
    json[difficultyKey] = settingNameOf(settings.difficulty);
    return json.dump(2) + "\n";
}

Settings settingsFromJson(std::string_view text)
{
    Settings settings; // the defaults, for whatever the text lacks

    // Not JSON at all: no exception, just a "discarded" value.
    const nlohmann::json json = nlohmann::json::parse(text, nullptr, false);
    if (!json.is_object()) {
        return settings;
    }

    for (const SettingKey& key : settingKeys) {
        const auto found = json.find(key.name);
        if (found != json.end() && found->is_boolean()) {
            settings.interfaceOptions.*key.toggle = found->get<bool>();
        }
    }

    const auto fullscreen = json.find(fullscreenKey);
    if (fullscreen != json.end() && fullscreen->is_boolean()) {
        settings.graphics.fullscreen = fullscreen->get<bool>();
    }

    // The window's size counts only as a pair of whole numbers, at least as
    // big as the smallest window the game allows.
    const auto width = json.find(windowWidthKey);
    const auto height = json.find(windowHeightKey);
    if (width != json.end() && height != json.end() && width->is_number_integer()
        && height->is_number_integer()) {
        const auto w = width->get<long long>();
        const auto h = height->get<long long>();
        if (w >= UiScale::minWindowWidth && h >= UiScale::minWindowHeight
            && w <= 100000 && h <= 100000) {
            settings.graphics.windowWidth = static_cast<int>(w);
            settings.graphics.windowHeight = static_cast<int>(h);
        }
    }
    // The difficulty counts only as one of its known names.
    const auto difficulty = json.find(difficultyKey);
    if (difficulty != json.end() && difficulty->is_string()) {
        if (const auto known = difficultyFromSettingName(difficulty->get<std::string>())) {
            settings.difficulty = *known;
        }
    }
    return settings;
}

Settings loadSettings(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file) {
        return Settings{};
    }
    const std::string text{std::istreambuf_iterator<char>(file), {}};
    return settingsFromJson(text);
}

bool saveSettings(const std::filesystem::path& path, const Settings& settings)
{
    std::ofstream file(path, std::ios::trunc);
    file << settingsToJson(settings);
    return static_cast<bool>(file);
}

std::filesystem::path settingsDirectory(const std::filesystem::path& home)
{
    return home / "Library" / "Application Support" / settingsFolderName;
}

std::filesystem::path windowsSettingsDirectory(const std::filesystem::path& appData)
{
    return appData / settingsFolderName;
}

std::vector<std::filesystem::path> olderSettingsFiles(
    const std::filesystem::path& executableDirectory)
{
    std::vector<std::filesystem::path> files{executableDirectory / settingsFileName};
    std::filesystem::path folder = executableDirectory;
    if (!folder.empty() && !folder.has_filename()) {
        folder = folder.parent_path(); // "…/MacOS/" is "…/MacOS"
    }
    const std::filesystem::path contents = folder.parent_path();
    const std::filesystem::path app = contents.parent_path();
    if (folder.filename() == "MacOS" && contents.filename() == "Contents"
        && app.extension() == ".app") {
        files.push_back(app.parent_path() / settingsFileName);
    }
    return files;
}

bool prepareSettingsFile(const std::filesystem::path& settingsFile,
    const std::vector<std::filesystem::path>& olderFiles)
{
    std::error_code error;
    std::filesystem::create_directories(settingsFile.parent_path(), error);
    if (!std::filesystem::is_directory(settingsFile.parent_path(), error)) {
        return false;
    }
    if (std::filesystem::exists(settingsFile, error)) {
        return true;
    }
    for (const std::filesystem::path& older : olderFiles) {
        if (std::filesystem::is_regular_file(older, error)) {
            std::filesystem::copy_file(older, settingsFile, error);
            break;
        }
    }
    return true;
}
