#include <catch2/catch_test_macros.hpp>

#include "game/settings.h"

#include <filesystem>
#include <fstream>

namespace {

DebugToggles someOff()
{
    DebugToggles settings;
    settings.centreMarker = false;
    settings.distantStars = false;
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

TEST_CASE("two sets of settings are equal only if every switch is the same")
{
    REQUIRE(DebugToggles{} == DebugToggles{});
    REQUIRE(someOff() != DebugToggles{});
}

TEST_CASE("settings turned into JSON and back are the same")
{
    REQUIRE(settingsFromJson(settingsToJson(someOff())) == someOff());
    REQUIRE(settingsFromJson(settingsToJson(DebugToggles{})) == DebugToggles{});
}

TEST_CASE("the settings file names every setting")
{
    const std::string json = settingsToJson(someOff());
    REQUIRE(json.find("\"sfera_dei_confini\": true") != std::string::npos);
    REQUIRE(json.find("\"riferimento_al_centro\": false") != std::string::npos);
    REQUIRE(json.find("\"pannello_informazioni\": true") != std::string::npos);
    REQUIRE(json.find("\"stelle_lontane\": false") != std::string::npos);
}

TEST_CASE("a setting missing from the file is ON")
{
    const DebugToggles settings = settingsFromJson(R"({ "stelle_lontane": false })");
    REQUIRE(settings.boundsSphere);
    REQUIRE(settings.centreMarker);
    REQUIRE(settings.infoPanel);
    REQUIRE_FALSE(settings.distantStars);
}

TEST_CASE("a setting that is not true or false is ON")
{
    const DebugToggles settings =
        settingsFromJson(R"({ "sfera_dei_confini": "no", "pannello_informazioni": 0 })");
    REQUIRE(settings == DebugToggles{});
}

TEST_CASE("text that is not JSON gives the default settings")
{
    REQUIRE(settingsFromJson("") == DebugToggles{});
    REQUIRE(settingsFromJson("{ sfera: OFF") == DebugToggles{});
    REQUIRE(settingsFromJson("[false, false]") == DebugToggles{});
}

TEST_CASE("a missing settings file gives the default settings")
{
    const TemporaryFile file("meteoroids-test-missing.json");
    REQUIRE(loadSettings(file.path()) == DebugToggles{});
}

TEST_CASE("settings saved to a file are read back the same")
{
    const TemporaryFile file("meteoroids-test-settings.json");

    REQUIRE(saveSettings(file.path(), someOff()));
    REQUIRE(loadSettings(file.path()) == someOff());

    // Saving again replaces what was there.
    REQUIRE(saveSettings(file.path(), DebugToggles{}));
    REQUIRE(loadSettings(file.path()) == DebugToggles{});
}

TEST_CASE("a damaged settings file gives the default settings")
{
    const TemporaryFile file("meteoroids-test-damaged.json");
    std::ofstream(file.path()) << "{ \"stelle_lontane\": fal";

    REQUIRE(loadSettings(file.path()) == DebugToggles{});
}

TEST_CASE("saving to a folder that does not exist fails without stopping the game")
{
    const std::filesystem::path nowhere =
        std::filesystem::temp_directory_path() / "meteoroids-no-such-folder" / "s.json";
    REQUIRE_FALSE(saveSettings(nowhere, someOff()));
}
