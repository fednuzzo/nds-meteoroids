#include "raylib.h"

#include "game/debug_scene.h"
#include "game/now_playing.h"
#include "game/screen_flow.h"
#include "game/settings.h"
#include "game/title_screen.h"
#include "game/ui_scale.h"
#include "view/debug_scene_view.h"
#include "view/now_playing_view.h"
#include "view/title_screen_view.h"

#include <ctime>
#include <filesystem>

namespace {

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
    input.menu = readMenuInput();
    return input;
}

} // namespace

// Opens the game window and shows the current screen until the player
// chooses "Esci" on the title screen or closes the window. Each frame: read
// the input, update the game logic, draw. The logic lives in src/game, the
// drawing in src/view.
int main()
{
    constexpr int windowWidth = 1280;
    constexpr int windowHeight = 720;

    // The window can be resized by dragging its edge, down to the smallest
    // size the interface allows; everything is drawn in proportion to its
    // height (ADR-9). On Retina screens sizes are in macOS's logical pixels.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI);
    InitWindow(windowWidth, windowHeight, "Meteoroids");
    SetWindowMinSize(UiScale::minWindowWidth, UiScale::minWindowHeight);
    SetTargetFPS(60);
    // Esc must not close the game: the game is left with "Esci".
    SetExitKey(KEY_NULL);

    Screen screen = firstScreen;
    TitleScreen titleScreen(static_cast<unsigned int>(std::time(nullptr)));
    // The user's settings live in a file next to the executable: read now,
    // written again whenever an option changes.
    const std::filesystem::path settingsPath =
        std::filesystem::path(GetApplicationDirectory()) / settingsFileName;
    DebugScene debugScene(loadSettings(settingsPath));
    DebugToggles savedSettings = debugScene.toggles();

    // The background music plays over and over, on every screen (ADR-10).
    // Its file sits next to the executable; if it is missing or cannot be
    // read, the game simply starts in silence.
    InitAudioDevice();
    const std::filesystem::path musicPath =
        std::filesystem::path(GetApplicationDirectory()) / backgroundTrack.file;
    Music music{};
    bool musicPlaying = false;
    if (IsAudioDeviceReady() && FileExists(musicPath.c_str())) {
        music = LoadMusicStream(musicPath.c_str());
        musicPlaying = IsMusicValid(music);
    }
    NowPlayingBanner nowPlaying;
    float musicSeconds = 0.0f;
    if (musicPlaying) {
        music.looping = true;
        SetMusicVolume(music, backgroundMusicVolume);
        PlayMusicStream(music);
        nowPlaying.show();
    }

    bool quitChosen = false;

    // WindowShouldClose() turns true when the window is closed.
    while (!quitChosen && !WindowShouldClose()) {
        if (musicPlaying) {
            UpdateMusicStream(music);
            // When the track wraps round, the note shows it again.
            const float playedSeconds = GetMusicTimePlayed(music);
            if (trackStartedAgain(musicSeconds, playedSeconds)) {
                nowPlaying.show();
            }
            musicSeconds = playedSeconds;
        }
        nowPlaying.update(GetFrameTime());

        ScreenInput screenInput;

        switch (screen) {
        case Screen::Title: {
            const TitleChoice choice =
                titleScreen.update(GetFrameTime(), readMenuInput());
            screenInput.debugChosen = choice == TitleChoice::OpenDebug;
            quitChosen = choice == TitleChoice::Quit;
            break;
        }
        case Screen::Debug: {
            const DebugSceneRequest request =
                debugScene.update(readDebugSceneInput(), GetFrameTime());
            screenInput.backToTitleChosen =
                request == DebugSceneRequest::BackToTitle;
            if (debugScene.toggles() != savedSettings) {
                saveSettings(settingsPath, debugScene.toggles());
                savedSettings = debugScene.toggles();
            }
            break;
        }
        }
        screen = nextScreen(screen, screenInput);

        // The mouse cursor is hidden and held inside the window only while
        // it turns the camera of the debug scene (never with the pause menu
        // open).
        const bool captureMouse =
            screen == Screen::Debug && debugScene.isMouseCaptured();
        if (captureMouse && !IsCursorHidden()) {
            DisableCursor();
        } else if (!captureMouse && IsCursorHidden()) {
            EnableCursor();
        }

        BeginDrawing();
        switch (screen) {
        case Screen::Title:
            drawTitleScreen(titleScreen);
            break;
        case Screen::Debug:
            drawDebugScene(debugScene);
            break;
        }
        if (musicPlaying) {
            drawNowPlaying(backgroundTrack, nowPlaying.alpha(), UiScale(GetScreenHeight()));
        }
        EndDrawing();
    }

    if (musicPlaying) {
        UnloadMusicStream(music);
    }
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
