#include "raylib.h"

#include "game/briefing.h"
#include "game/debug_scene.h"
#include "game/difficulty_screen.h"
#include "game/explosion_sound.h"
#include "game/laser_sound.h"
#include "game/objective_sound.h"
#include "game/maps_screen.h"
#include "game/menu_sound.h"
#include "game/mission_scene.h"
#include "game/now_playing.h"
#include "game/victory_sound.h"
#include "game/options_screen.h"
#include "game/resolutions.h"
#include "game/resource_paths.h"
#include "game/screen_flow.h"
#include "game/settings.h"
#include "game/ship_model.h"
#include "game/space_map.h"
#include "game/studio_badge.h"
#include "game/title_screen.h"
#include "game/ui_scale.h"
#include "view/briefing_view.h"
#include "view/cloud_puff.h"
#include "view/debug_scene_view.h"
#include "view/earth_view.h"
#include "view/menu_view.h"
#include "view/mission_scene_view.h"
#include "view/now_playing_view.h"
#include "view/options_view.h"
#include "view/meteoroid_view.h"
#include "view/shield_view.h"
#include "view/planet_view.h"
#include "view/ship_view.h"
#include "view/star_glow.h"
#include "view/studio_badge_view.h"
#include "view/sun_view.h"
#include "view/title_screen_view.h"
#include "view/world_view.h"

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <optional>
#include <vector>

namespace {

// The folder of the files that are not made by code: inside the app,
// Contents/Resources; out of one, next to the executable (NDS-METEOR-95).
std::filesystem::path resourcesFolder()
{
    return resourceDirectory(GetApplicationDirectory());
}

// A short sound effect (ADR-13) with a few voices of it, played in turn, so
// that a new one does not cut short the one still sounding. Without its file,
// or without sound, it stays silent.
class SoundVoices {
public:
    // `pitch` is how high it sounds: 1 as in its file, 0.5 half as high.
    SoundVoices(const SoundEffect& effect, int voices, float pitch = 1.0f)
        : volume_(effect.volume)
    {
        const std::filesystem::path path =
            resourcesFolder() / effect.file;
        if (!IsAudioDeviceReady() || !FileExists(path.string().c_str())) {
            return;
        }
        sound_ = LoadSound(path.string().c_str());
        if (!IsSoundValid(sound_)) {
            return;
        }
        for (int i = 0; i < voices; ++i) {
            voices_.push_back(LoadSoundAlias(sound_));
            SetSoundPitch(voices_.back(), pitch);
        }
    }
    SoundVoices(const SoundVoices&) = delete;
    SoundVoices& operator=(const SoundVoices&) = delete;

    // Whether the sound could be loaded.
    bool loaded() const
    {
        return !voices_.empty();
    }

    // Plays the sound on the next voice, as loud as it usually is...
    void play()
    {
        play(volume_);
    }

    // ...or at `volume`, from 0 to 1.
    void play(float volume)
    {
        if (voices_.empty()) {
            return;
        }
        SetSoundVolume(voices_[next_], volume);
        PlaySound(voices_[next_]);
        next_ = (next_ + 1) % voices_.size();
    }

    // Lets the sound go, before the audio device closes.
    void unload()
    {
        for (Sound& voice : voices_) {
            UnloadSoundAlias(voice);
        }
        if (!voices_.empty()) {
            UnloadSound(sound_);
        }
        voices_.clear();
    }

private:
    Sound sound_{};
    std::vector<Sound> voices_;
    float volume_ = 1.0f;
    std::size_t next_ = 0;
};

// 1 while the first key is held, -1 while the second is, 0 otherwise.
float keyAxis(int positiveKey, int negativeKey)
{
    float value = 0.0f;
    if (IsKeyDown(positiveKey)) {
        value += 1.0f;
    }
    if (IsKeyDown(negativeKey)) {
        value -= 1.0f;
    }
    return value;
}

// Reads the keys that move through a menu.
MenuInput readMenuInput()
{
    MenuInput input;
    input.up = IsKeyPressed(KEY_UP);
    input.down = IsKeyPressed(KEY_DOWN);
    input.confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    input.back = IsKeyPressed(KEY_ESCAPE);
    return input;
}

// Reads the keys and the mouse used in the debug scene.
DebugSceneInput readDebugSceneInput()
{
    DebugSceneInput input;
    input.camera.forward = keyAxis(KEY_W, KEY_S);
    input.camera.right = keyAxis(KEY_D, KEY_A);
    input.camera.up = keyAxis(KEY_E, KEY_Q);

    const Vector2 mouseMovement = GetMouseDelta();
    input.camera.lookRight = mouseMovement.x;
    input.camera.lookUp = -mouseMovement.y; // on screen, y grows downwards

    input.toggleMouse = IsKeyPressed(KEY_TAB);
    input.togglePause = IsKeyPressed(KEY_SPACE);
    input.toggleSlowMotion = IsKeyPressed(KEY_T);
    input.stepFrame = IsKeyPressed(KEY_N);
    input.reset = IsKeyPressed(KEY_R);
    input.startTutorial = IsKeyPressed(KEY_M);
    input.fire = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    input.menu = readMenuInput();
    return input;
}

// Reads the keys and the mouse used in a mission: only flying, firing and
// the pause menu.
MissionSceneInput readMissionSceneInput()
{
    MissionSceneInput input;
    input.camera.forward = keyAxis(KEY_W, KEY_S);
    input.camera.right = keyAxis(KEY_D, KEY_A);
    input.camera.up = keyAxis(KEY_E, KEY_Q);

    const Vector2 mouseMovement = GetMouseDelta();
    input.camera.lookRight = mouseMovement.x;
    input.camera.lookUp = -mouseMovement.y; // on screen, y grows downwards

    input.fire = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    input.menu = readMenuInput();
    return input;
}

// The size of the screen the window is on, in logical pixels.
Resolution screenSize()
{
    const int monitor = GetCurrentMonitor();
    return {GetMonitorWidth(monitor), GetMonitorHeight(monitor)};
}

bool isFullscreen()
{
    return IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
}

// Puts a window of the given size in the middle of the screen.
void resizeWindow(int width, int height)
{
    SetWindowSize(width, height);
    const Resolution screen = screenSize();
    if (screen.width > width && screen.height > height) {
        SetWindowPosition((screen.width - width) / 2, (screen.height - height) / 2);
    }
}

// Makes the window match the graphics settings: full screen without
// changing the screen's video mode, or a window of the size chosen.
void applyGraphics(const GraphicsSettings& graphics)
{
    if (graphics.fullscreen != isFullscreen()) {
        ToggleBorderlessWindowed();
    }
    if (!graphics.fullscreen
        && (GetScreenWidth() != graphics.windowWidth
            || GetScreenHeight() != graphics.windowHeight)) {
        resizeWindow(graphics.windowWidth, graphics.windowHeight);
    }
}

} // namespace

// Opens the game window and shows the current screen until the player
// chooses "Esci" on the title screen or closes the window. Each frame: read
// the input, update the game logic, draw. The logic lives in src/game, the
// drawing in src/view.
int main()
{
    // The user's settings live in the user's data folder, on the Mac
    // ~/Library/Application Support/Meteoroids and on Windows
    // %APPDATA%\Meteoroids (NDS-METEOR-101): read now, written again whenever
    // an option changes (ADR-8). A file an older game kept next to itself is
    // brought over once (NDS-METEOR-96). Without that folder they stay next
    // to the executable, as before.
    const std::filesystem::path executableDirectory(GetApplicationDirectory());
    std::filesystem::path settingsPath = executableDirectory / settingsFileName;
#ifdef _WIN32
    // Read as wide characters, so that a user name with accents still works.
    const wchar_t* appData = _wgetenv(L"APPDATA");
    const bool hasDataFolder = appData != nullptr && *appData != L'\0';
    const std::filesystem::path dataFolder =
        hasDataFolder ? windowsSettingsDirectory(appData) : std::filesystem::path();
#else
    const char* home = std::getenv("HOME");
    const bool hasDataFolder = home != nullptr && *home != '\0';
    const std::filesystem::path dataFolder =
        hasDataFolder ? settingsDirectory(home) : std::filesystem::path();
#endif
    if (hasDataFolder) {
        const std::filesystem::path wanted = dataFolder / settingsFileName;
        if (prepareSettingsFile(wanted, olderSettingsFiles(executableDirectory))) {
            settingsPath = wanted;
        }
    }
    Settings settings = loadSettings(settingsPath);

    // The window can be resized by dragging its edge, down to the smallest
    // size the interface allows; everything is drawn in proportion to its
    // height (ADR-9). On Retina screens sizes are in macOS's logical pixels.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI);
    InitWindow(settings.graphics.windowWidth, settings.graphics.windowHeight, "Meteoroids");
    SetWindowMinSize(UiScale::minWindowWidth, UiScale::minWindowHeight);
    SetTargetFPS(60);
    // Esc must not close the game: the game is left with "Esci".
    SetExitKey(KEY_NULL);

    // A saved window that does not fit on this screen goes back to 1280x720.
    const Resolution screenAtStart = screenSize();
    if (!fitsOnScreen({settings.graphics.windowWidth, settings.graphics.windowHeight},
            screenAtStart.width, screenAtStart.height)) {
        settings.graphics.windowWidth = GraphicsSettings{}.windowWidth;
        settings.graphics.windowHeight = GraphicsSettings{}.windowHeight;
        resizeWindow(settings.graphics.windowWidth, settings.graphics.windowHeight);
    }
    // By default the game starts in full screen.
    applyGraphics(settings.graphics);
    // The stars' halo is made by code, once the window is open.
    loadStarGlow();
    loadCloudPuff();
    loadSun();
    // The studio's logo sits with the other files (ADR-11); without it the
    // title screen shows the studio's name alone.
    loadStudioLogo(resourcesFolder() / studio.logoFile);

    Screen screen = firstScreen;
    TitleScreen titleScreen(static_cast<unsigned int>(std::time(nullptr)));
    // The scene being played, the debug scene or a mission, each in its own
    // map (src/game/space_map). Only the one on the screen exists: it is
    // made on entering and let go on leaving, with its planets on the
    // graphics card (NDS-METEOR-106).
    std::optional<DebugScene> debugScene;
    std::optional<MissionScene> missionScene;
    loadShip(makeShipModel());
    // The options, opened over the title or over the paused debug scene.
    OptionsScreen options(settings);
    // A new campaign: its level of difficulty, chosen over the title's stars
    // and kept for the campaign (the options keep their own), then the
    // briefing of its first mission, the tutorial.
    DifficultyScreen difficultyScreen;
    // The menu behind "Debug": the maps the debug scene can open in.
    MapsScreen mapsScreen(debugMaps());
    BriefingScreen briefingScreen(tutorialBriefing());
    // The screen that closes the tutorial (NDS-METEOR-89).
    BriefingScreen debriefingScreen(tutorialDebriefing(), BriefingScreen::backToTitleEntry);
    Difficulty campaignDifficulty = settings.difficulty;

    // The background music plays over and over (ADR-10): one track on the
    // title's screens, another in the game's scenes (NDS-METEOR-74). Their
    // files sit next to the executable; if one is missing or cannot be
    // read, that music is simply silent.
    InitAudioDevice();
    struct LoadedTrack {
        const Track* track;
        Music music{};
        bool valid = false;
    };
    auto loadTrack = [](const Track& track) {
        LoadedTrack loaded{&track};
        const std::filesystem::path path =
            resourcesFolder() / track.file;
        if (IsAudioDeviceReady() && FileExists(path.string().c_str())) {
            loaded.music = LoadMusicStream(path.string().c_str());
            loaded.valid = IsMusicValid(loaded.music);
            if (loaded.valid) {
                loaded.music.looping = true;
                SetMusicVolume(loaded.music, backgroundMusicVolume);
            }
        }
        return loaded;
    };
    LoadedTrack titleMusic = loadTrack(titleTrack);
    LoadedTrack gameMusic = loadTrack(inGameTrack);
    auto musicFor = [&](Screen shown) -> LoadedTrack& {
        return &trackFor(shown) == &titleTrack ? titleMusic : gameMusic;
    };

    // The menus click (ADR-13): a short sound, loaded whole, played each time
    // a menu is used. Without its file the menus are silent.
    const std::filesystem::path clickPath =
        resourcesFolder() / menuClickSound.file;
    Sound click{};
    bool clickLoaded = false;
    if (IsAudioDeviceReady() && FileExists(clickPath.string().c_str())) {
        click = LoadSound(clickPath.string().c_str());
        clickLoaded = IsSoundValid(click);
        if (clickLoaded) {
            SetSoundVolume(click, menuClickSound.volume);
        }
    }
    // The shot of the lasers (NDS-METEOR-77) and the explosions
    // (NDS-METEOR-78), each with a few voices of its sound, so that a new one
    // does not cut the one before short.
    SoundVoices shot(laserShotSound, laser_sound::voices);
    SoundVoices explosion(explosionSound, explosion_sound::voices);
    // The same explosion from far away, deeper: a meteoroid fallen on the
    // world below (NDS-METEOR-110).
    SoundVoices impact(explosionSound, impact_sound::voices, impact_sound::pitch);
    // The ding of an indicator reached (NDS-METEOR-79).
    SoundVoices ding(objectiveSound, objective_sound::voices);
    // The victory jingle (NDS-METEOR-90): once, as a victory screen opens.
    SoundVoices victory(victorySound, 1);
    VictoryJingle victoryJingle;
    // After the flight's step: a shot for each pair of lasers fired; one
    // explosion if there were any, and one ding if an indicator was reached,
    // as several in the same frame would only stack the same sound on itself.
    auto playFlightSounds = [&](const Flight& flight) {
        for (int i = 0; i < flight.shotsFired(); ++i) {
            shot.play();
        }
        if (flight.explosions() > 0) {
            explosion.play();
        } else if (flight.dents() > 0) {
            explosion.play(explosion_sound::dentVolume);
        }
        if (const std::optional<float> radius = flight.largestLanding()) {
            impact.play(impactVolume(*radius));
        }
        if (flight.indicatorsReached() > 0 || flight.bonusesTaken() > 0) {
            ding.play();
        }
    };
    // Clicks if a menu was used in this frame; Esc only where it does something.
    auto clickIfUsed = [&](const MenuInput& input, bool escCounts = true) {
        if (clickLoaded && menuClicks(input, escCounts)) {
            PlaySound(click);
        }
    };
    NowPlayingBanner nowPlaying;
    float musicSeconds = 0.0f;
    // The track playing now: the one of the first screen.
    LoadedTrack* playing = &musicFor(firstScreen);
    if (playing->valid) {
        PlayMusicStream(playing->music);
        nowPlaying.show();
    }

    bool quitChosen = false;

    // WindowShouldClose() turns true when the window is closed.
    while (!quitChosen && !WindowShouldClose()) {
        // A victory screen that opens plays the jingle, and the music waits
        // for it (NDS-METEOR-90); without its file the music does not wait.
        const bool musicWasHeld = victoryJingle.holdsMusic();
        if (victoryJingle.update(screen, GetFrameTime())) {
            victory.play();
            if (!victory.loaded()) {
                victoryJingle.finish();
            }
        }
        // A screen with the other track stops the one playing and starts its
        // own from the beginning, and the note shows it.
        LoadedTrack& wanted = musicFor(screen);
        if (&wanted != playing) {
            if (playing->valid) {
                StopMusicStream(playing->music);
            }
            playing = &wanted;
            musicSeconds = 0.0f;
            if (playing->valid && !victoryJingle.holdsMusic()) {
                PlayMusicStream(playing->music);
                nowPlaying.show();
            }
        }
        if (victoryJingle.holdsMusic()) {
            if (playing->valid && IsMusicStreamPlaying(playing->music)) {
                StopMusicStream(playing->music);
            }
        } else if (musicWasHeld && playing->valid) {
            // The jingle is over: the track starts again from the beginning.
            PlayMusicStream(playing->music);
            musicSeconds = 0.0f;
            nowPlaying.show();
        }
        if (playing->valid && !victoryJingle.holdsMusic()) {
            UpdateMusicStream(playing->music);
            // When the track wraps round, the note shows it again.
            const float playedSeconds = GetMusicTimePlayed(playing->music);
            if (trackStartedAgain(musicSeconds, playedSeconds)) {
                nowPlaying.show();
            }
            musicSeconds = playedSeconds;
        }
        nowPlaying.update(GetFrameTime());

        // A window dragged to another size keeps that size next time.
        if (IsWindowResized() && !isFullscreen()
            && (GetScreenWidth() != settings.graphics.windowWidth
                || GetScreenHeight() != settings.graphics.windowHeight)) {
            settings.graphics.windowWidth = GetScreenWidth();
            settings.graphics.windowHeight = GetScreenHeight();
            saveSettings(settingsPath, settings);
            options.showSettings(settings);
        }

        ScreenInput screenInput;

        if (options.isOpen()) {
            // Only the options listen to the keys. The title's stars keep
            // flying; the debug scene is paused under them anyway.
            const MenuInput menuInput = readMenuInput();
            clickIfUsed(menuInput);
            if (options.update(menuInput, settings) == OptionsScreenEvent::Changed) {
                saveSettings(settingsPath, settings);
                if (debugScene) {
                    debugScene->setToggles(settings.interfaceOptions);
                    debugScene->setDifficulty(settings.difficulty);
                }
                applyGraphics(settings.graphics);
            }
            if (screen == Screen::Title) {
                titleScreen.update(GetFrameTime(), MenuInput{});
            }
        } else {
            switch (screen) {
            case Screen::Title: {
                const MenuInput menuInput = readMenuInput();
                clickIfUsed(menuInput, false); // Esc does nothing on the title
                const TitleChoice choice = titleScreen.update(GetFrameTime(), menuInput);
                screenInput.debugChosen = choice == TitleChoice::OpenDebug;
                screenInput.newCampaignChosen = choice == TitleChoice::NewCampaign;
                if (choice == TitleChoice::NewCampaign) {
                    difficultyScreen.open();
                }
                quitChosen = choice == TitleChoice::Quit;
                if (choice == TitleChoice::OpenOptions) {
                    const Resolution screenNow = screenSize();
                    options.open(settings, resolutionsThatFit(screenNow.width, screenNow.height));
                }
                break;
            }
            case Screen::ChooseMap: {
                titleScreen.update(GetFrameTime(), MenuInput{});
                const MenuInput menuInput = readMenuInput();
                clickIfUsed(menuInput);
                const MapChoice choice = mapsScreen.update(menuInput);
                screenInput.mapChosen = choice == MapChoice::Chosen;
                screenInput.mapBack = choice == MapChoice::Back;
                break;
            }
            case Screen::ChooseDifficulty: {
                // The title's stars keep flying behind.
                titleScreen.update(GetFrameTime(), MenuInput{});
                const MenuInput menuInput = readMenuInput();
                clickIfUsed(menuInput);
                const DifficultyChoice choice = difficultyScreen.update(menuInput);
                screenInput.difficultyChosen = choice == DifficultyChoice::Chosen;
                screenInput.difficultyBack = choice == DifficultyChoice::Back;
                if (choice == DifficultyChoice::Chosen) {
                    campaignDifficulty = difficultyScreen.selected();
                }
                break;
            }
            case Screen::Briefing: {
                titleScreen.update(GetFrameTime(), MenuInput{});
                const MenuInput menuInput = readMenuInput();
                clickIfUsed(menuInput, false); // no way back from a briefing
                screenInput.missionStarted = briefingScreen.update(menuInput);
                break;
            }
            case Screen::Debriefing: {
                titleScreen.update(GetFrameTime(), MenuInput{});
                const MenuInput menuInput = readMenuInput();
                clickIfUsed(menuInput, false); // Esc does nothing here
                screenInput.backToTitleChosen = debriefingScreen.update(menuInput);
                break;
            }
            case Screen::Mission: {
                const MissionSceneInput input = readMissionSceneInput();
                // The pause menu clicks: Esc opens it, then it is used.
                if (missionScene->pauseMenu().isOpen() || input.menu.back) {
                    clickIfUsed(input.menu);
                }
                const MissionSceneRequest request = missionScene->update(input, GetFrameTime());
                playFlightSounds(missionScene->flight());
                screenInput.backToTitleChosen = request == MissionSceneRequest::BackToTitle;
                screenInput.missionCompleted = request == MissionSceneRequest::Completed;
                if (request == MissionSceneRequest::OpenOptions) {
                    const Resolution screenNow = screenSize();
                    options.open(settings, resolutionsThatFit(screenNow.width, screenNow.height));
                }
                break;
            }
            case Screen::Debug: {
                const DebugSceneInput input = readDebugSceneInput();
                if (debugScene->pauseMenu().isOpen() || input.menu.back) {
                    clickIfUsed(input.menu);
                }
                const DebugSceneRequest request = debugScene->update(input, GetFrameTime());
                playFlightSounds(debugScene->flight());
                screenInput.backToTitleChosen =
                    request == DebugSceneRequest::BackToTitle;
                if (request == DebugSceneRequest::OpenOptions) {
                    const Resolution screenNow = screenSize();
                    options.open(settings, resolutionsThatFit(screenNow.width, screenNow.height));
                }
                break;
            }
            }
        }
        const Screen before = screen;
        screen = nextScreen(screen, screenInput);
        if (screen != before) {
            // The map left behind goes first, so there are never two.
            if (debugScene || missionScene) {
                unloadPlanets();
                unloadWorld();
                unloadMeteoroids();
                debugScene.reset();
                missionScene.reset();
            }
            if (screen == Screen::Debug) {
                debugScene.emplace(settings.interfaceOptions, mapsScreen.selected());
                debugScene->setDifficulty(settings.difficulty);
                loadPlanets(debugScene->planets());
                loadWorld(debugScene->flight().makeWorld());
            } else if (screen == Screen::Mission) {
                missionScene.emplace(tutorialMap());
                missionScene->start(
                    tutorialMission(missionScene->flight().bounds().centre, campaignDifficulty),
                    campaignDifficulty);
                loadPlanets(missionScene->flight().planets());
                loadWorld(missionScene->flight().makeWorld());
            }
        }

        // The mouse cursor is hidden and held inside the window only while
        // it turns the ship, in the debug scene or in a mission (never with
        // a pause menu open).
        const bool captureMouse = (screen == Screen::Debug && debugScene->isMouseCaptured())
            || (screen == Screen::Mission && missionScene->isMouseCaptured());
        if (captureMouse && !IsCursorHidden()) {
            DisableCursor();
        } else if (!captureMouse && IsCursorHidden()) {
            EnableCursor();
        }

        BeginDrawing();
        switch (screen) {
        case Screen::Title:
            drawTitleScreen(titleScreen, !options.isOpen());
            break;
        case Screen::Debug:
            drawDebugScene(*debugScene, !options.isOpen());
            break;
        case Screen::ChooseMap:
            drawTitleScreen(titleScreen, false);
            drawMenuWithHeading(MapsScreen::headingText, mapsScreen.menu(),
                UiScale(GetScreenHeight()));
            break;
        case Screen::ChooseDifficulty:
            drawTitleScreen(titleScreen, false);
            drawMenuWithHeading(DifficultyScreen::headingText, difficultyScreen.menu(),
                UiScale(GetScreenHeight()));
            break;
        case Screen::Briefing:
            drawTitleScreen(titleScreen, false);
            drawBriefing(briefingScreen, UiScale(GetScreenHeight()));
            break;
        case Screen::Debriefing:
            drawTitleScreen(titleScreen, false);
            drawBriefing(debriefingScreen, UiScale(GetScreenHeight()));
            break;
        case Screen::Mission:
            drawMissionScene(*missionScene, !options.isOpen());
            break;
        }
        // The studio's badge stays on the title also while the options are
        // open; the options are drawn over everything else.
        if (showsStudioBadge(screen)) {
            drawStudioBadge(UiScale(GetScreenHeight()));
        }
        drawOptionsScreen(options, UiScale(GetScreenHeight()));
        if (playing->valid) {
            drawNowPlaying(*playing->track, nowPlaying.alpha(), UiScale(GetScreenHeight()));
        }
        EndDrawing();
    }

    for (LoadedTrack* loaded : {&titleMusic, &gameMusic}) {
        if (loaded->valid) {
            UnloadMusicStream(loaded->music);
        }
    }
    if (clickLoaded) {
        UnloadSound(click);
    }
    shot.unload();
    explosion.unload();
    impact.unload();
    ding.unload();
    victory.unload();
    CloseAudioDevice();
    if (debugScene || missionScene) {
        unloadPlanets();
        unloadWorld();
        unloadMeteoroids();
    }
    unloadShield();
    unloadShip();
    unloadStudioLogo();
    unloadStarGlow();
    unloadCloudPuff();
    unloadSun();
    unloadEarth();
    CloseWindow();
    return 0;
}
