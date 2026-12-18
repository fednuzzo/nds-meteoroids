#include <catch2/catch_test_macros.hpp>

#include "game/settings.h"

#include <filesystem>
#include <fstream>

namespace {

Settings someChanged()
{
    Settings settings;
    settings.interfaceOptions.centreMarker = false;
    settings.interfaceOptions.distantStars = false;
    settings.interfaceOptions.sun = false;
    settings.interfaceOptions.planets = false;
    settings.interfaceOptions.ship = false;
    settings.interfaceOptions.aim = false;
    settings.interfaceOptions.buoys = false;
    settings.interfaceOptions.objectives = false;
    settings.interfaceOptions.wind = false;
    settings.graphics.fullscreen = false;
    settings.graphics.windowWidth = 1600;
    settings.graphics.windowHeight = 900;
    settings.difficulty = Difficulty::Extreme;
    return settings;
}

// A file in the system's temporary folder, removed before and after use.
class TemporaryFile {
public:
    explicit TemporaryFile(const char* name)
        : path_(std::filesystem::temp_directory_path() / name)
    {
        std::filesystem::remove(path_);
    }
    ~TemporaryFile() { std::filesystem::remove(path_); }
    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;

    const std::filesystem::path& path() const { return path_; }

private:
    std::filesystem::path path_;
};

} // namespace

TEST_CASE("two sets of settings are equal only if every setting is the same")
{
    REQUIRE(DebugToggles{} == DebugToggles{});
    REQUIRE(Settings{} == Settings{});
    REQUIRE(someChanged() != Settings{});

    Settings onlyWider;
    onlyWider.graphics.windowWidth = 1281;
    REQUIRE(onlyWider != Settings{});
}

TEST_CASE("by default everything is shown and the game is in full screen")
{
    const Settings settings;
    REQUIRE(settings.interfaceOptions == DebugToggles{});
    REQUIRE(settings.graphics.fullscreen);
    REQUIRE(settings.graphics.windowWidth == 1280);
    REQUIRE(settings.graphics.windowHeight == 720);
}

TEST_CASE("settings turned into JSON and back are the same")
{
    REQUIRE(settingsFromJson(settingsToJson(someChanged())) == someChanged());
    REQUIRE(settingsFromJson(settingsToJson(Settings{})) == Settings{});
}

TEST_CASE("the settings file names every setting")
{
    const std::string json = settingsToJson(someChanged());
    REQUIRE(json.find("\"sfera_dei_confini\": true") != std::string::npos);
    REQUIRE(json.find("\"riferimento_al_centro\": false") != std::string::npos);
    REQUIRE(json.find("\"pannello_informazioni\": true") != std::string::npos);
    REQUIRE(json.find("\"stelle_lontane\": false") != std::string::npos);
    REQUIRE(json.find("\"sole\": false") != std::string::npos);
    REQUIRE(json.find("\"pianeti\": false") != std::string::npos);
    REQUIRE(json.find("\"navetta\": false") != std::string::npos);
    REQUIRE(json.find("\"mirino\": false") != std::string::npos);
    REQUIRE(json.find("\"boe\": false") != std::string::npos);
    REQUIRE(json.find("\"obiettivi\": false") != std::string::npos);
    REQUIRE(json.find("\"vento\": false") != std::string::npos);
    REQUIRE(json.find("\"schermo_intero\": false") != std::string::npos);
    REQUIRE(json.find("\"finestra_larghezza\": 1600") != std::string::npos);
    REQUIRE(json.find("\"finestra_altezza\": 900") != std::string::npos);
    REQUIRE(json.find("\"difficolta\": \"estrema\"") != std::string::npos);
}

TEST_CASE("a setting missing from the file is ON")
{
    const DebugToggles options = settingsFromJson(R"({ "stelle_lontane": false })").interfaceOptions;
    REQUIRE(options.boundsSphere);
    REQUIRE(options.centreMarker);
    REQUIRE(options.infoPanel);
    REQUIRE_FALSE(options.distantStars);
    REQUIRE(options.sun);
    REQUIRE(options.planets);
    REQUIRE(options.ship);
    REQUIRE(options.aim);
    REQUIRE(options.buoys);
    REQUIRE(options.objectives);
    REQUIRE(options.wind);
}

TEST_CASE("a file written before the graphics settings starts in full screen")
{
    const Settings settings = settingsFromJson(R"({
        "sfera_dei_confini": false, "riferimento_al_centro": true,
        "pannello_informazioni": true, "stelle_lontane": true })");
    REQUIRE_FALSE(settings.interfaceOptions.boundsSphere);
    REQUIRE(settings.graphics == GraphicsSettings{});
    REQUIRE(settings.graphics.fullscreen);
}

TEST_CASE("a window too small, or not a pair of whole numbers, goes back to 1280x720")
{
    const GraphicsSettings defaults;
    REQUIRE(settingsFromJson(R"({ "finestra_larghezza": 600, "finestra_altezza": 900 })").graphics
        == defaults);
    REQUIRE(settingsFromJson(R"({ "finestra_larghezza": 1600, "finestra_altezza": 300 })").graphics
        == defaults);
    REQUIRE(settingsFromJson(R"({ "finestra_larghezza": 1600.5, "finestra_altezza": 900 })").graphics
        == defaults);
    REQUIRE(settingsFromJson(R"({ "finestra_larghezza": "1600", "finestra_altezza": 900 })").graphics
        == defaults);
    REQUIRE(settingsFromJson(R"({ "finestra_larghezza": 1600 })").graphics == defaults);

    // The smallest window the game allows is still fine.
    const GraphicsSettings smallest =
        settingsFromJson(R"({ "finestra_larghezza": 640, "finestra_altezza": 360 })").graphics;
    REQUIRE(smallest.windowWidth == 640);
    REQUIRE(smallest.windowHeight == 360);
}

TEST_CASE("a setting that is not true or false is ON")
{
    const Settings settings = settingsFromJson(
        R"({ "sfera_dei_confini": "no", "pannello_informazioni": 0, "schermo_intero": "no" })");
    REQUIRE(settings == Settings{});
}

TEST_CASE("text that is not JSON gives the default settings")
{
    REQUIRE(settingsFromJson("") == Settings{});
    REQUIRE(settingsFromJson("{ sfera: OFF") == Settings{});
    REQUIRE(settingsFromJson("[false, false]") == Settings{});
}

TEST_CASE("a missing settings file gives the default settings")
{
    const TemporaryFile file("meteoroids-test-missing.json");
    REQUIRE(loadSettings(file.path()) == Settings{});
}

TEST_CASE("settings saved to a file are read back the same")
{
    const TemporaryFile file("meteoroids-test-settings.json");

    REQUIRE(saveSettings(file.path(), someChanged()));
    REQUIRE(loadSettings(file.path()) == someChanged());

    // Saving again replaces what was there.
    REQUIRE(saveSettings(file.path(), Settings{}));
    REQUIRE(loadSettings(file.path()) == Settings{});
}

TEST_CASE("a damaged settings file gives the default settings")
{
    const TemporaryFile file("meteoroids-test-damaged.json");
    std::ofstream(file.path()) << "{ \"stelle_lontane\": fal";

    REQUIRE(loadSettings(file.path()) == Settings{});
}

TEST_CASE("saving to a folder that does not exist fails without stopping the game")
{
    const std::filesystem::path nowhere =
        std::filesystem::temp_directory_path() / "meteoroids-no-such-folder" / "s.json";
    REQUIRE_FALSE(saveSettings(nowhere, someChanged()));
}

TEST_CASE("the difficulty is saved by name, and Normale when missing or unknown")
{
    Settings settings;
    REQUIRE(settings.difficulty == Difficulty::Normal);
    settings.difficulty = Difficulty::Hard;
    const std::string json = settingsToJson(settings);
    REQUIRE(json.find("\"difficolta\": \"difficile\"") != std::string::npos);
    REQUIRE(settingsFromJson(json).difficulty == Difficulty::Hard);

    REQUIRE(settingsFromJson("{}").difficulty == Difficulty::Normal);
    REQUIRE(settingsFromJson(R"({"difficolta": "impossibile"})").difficulty == Difficulty::Normal);
    REQUIRE(settingsFromJson(R"({"difficolta": 3})").difficulty == Difficulty::Normal);
}

namespace {

// A folder in the system's temporary folder, empty at the start and removed
// at the end.
class TemporaryFolder {
public:
    explicit TemporaryFolder(const char* name)
        : path_(std::filesystem::temp_directory_path() / name)
    {
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
    }
    ~TemporaryFolder() { std::filesystem::remove_all(path_); }
    TemporaryFolder(const TemporaryFolder&) = delete;
    TemporaryFolder& operator=(const TemporaryFolder&) = delete;

    const std::filesystem::path& path() const { return path_; }

private:
    std::filesystem::path path_;
};

} // namespace

TEST_CASE("the settings live in Application Support, in the user's home folder")
{
    REQUIRE(settingsDirectory("/Users/someone")
        == std::filesystem::path("/Users/someone/Library/Application Support/Meteoroids"));
}

TEST_CASE("on Windows the settings live in the user's data folder")
{
    REQUIRE(windowsSettingsDirectory("C:/Users/someone/AppData/Roaming")
        == std::filesystem::path("C:/Users/someone/AppData/Roaming") / "Meteoroids");
    REQUIRE(windowsSettingsDirectory("C:/Users/someone/AppData/Roaming").filename() == "Meteoroids");
}

TEST_CASE("an older file is looked for next to the executable, and next to the app when in one")
{
    const auto plain = olderSettingsFiles("/Users/someone/meteoroids/build");
    REQUIRE(plain == std::vector<std::filesystem::path>{
        "/Users/someone/meteoroids/build/meteoroids-settings.json"});

    const auto inApp = olderSettingsFiles("/Users/someone/meteoroids/build/Meteoroids.app/Contents/MacOS/");
    REQUIRE(inApp.size() == 2);
    REQUIRE(inApp[1] == std::filesystem::path("/Users/someone/meteoroids/build/meteoroids-settings.json"));
}

TEST_CASE("getting the settings file ready creates its folder")
{
    TemporaryFolder home("meteoroids-settings-home-1");
    const std::filesystem::path file = settingsDirectory(home.path()) / settingsFileName;
    REQUIRE(prepareSettingsFile(file, {}));
    REQUIRE(std::filesystem::is_directory(file.parent_path()));
    REQUIRE_FALSE(std::filesystem::exists(file));
}

TEST_CASE("an older settings file is brought over once, and never over a newer one")
{
    TemporaryFolder home("meteoroids-settings-home-2");
    const std::filesystem::path older = home.path() / "build" / settingsFileName;
    std::filesystem::create_directories(older.parent_path());
    REQUIRE(saveSettings(older, someChanged()));

    const std::filesystem::path file = settingsDirectory(home.path()) / settingsFileName;
    REQUIRE(prepareSettingsFile(file, {home.path() / "nowhere.json", older}));
    REQUIRE(loadSettings(file) == someChanged());

    // Changed in the new place, the older file no longer counts.
    REQUIRE(saveSettings(file, Settings{}));
    REQUIRE(prepareSettingsFile(file, {older}));
    REQUIRE(loadSettings(file) == Settings{});
}

TEST_CASE("a folder that cannot be made leaves the settings where they were")
{
    TemporaryFolder home("meteoroids-settings-home-3");
    const std::filesystem::path blocker = home.path() / "Library";
    std::ofstream(blocker) << "a file where a folder should be";
    const std::filesystem::path file = settingsDirectory(home.path()) / settingsFileName;
    REQUIRE_FALSE(prepareSettingsFile(file, {}));
}
