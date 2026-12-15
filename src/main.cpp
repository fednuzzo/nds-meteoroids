#include "raylib.h"

#include "game/screen_flow.h"
#include "game/title_screen.h"
#include "view/title_screen_view.h"

#include <ctime>

// Opens the game window and shows the current screen until the player
// presses Esc or closes the window. Each frame: read the input, update the
// game logic, draw. The logic lives in src/game, the drawing in src/view.
int main()
{
    constexpr int windowWidth = 1280;
    constexpr int windowHeight = 720;

    InitWindow(windowWidth, windowHeight, "Meteoroids");
    SetTargetFPS(60);

    Screen screen = firstScreen;
    TitleScreen titleScreen(static_cast<unsigned int>(std::time(nullptr)));

    // WindowShouldClose() turns true on Esc or when the window is closed.
    while (!WindowShouldClose()) {
        const bool confirmPressed =
            IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
        screen = nextScreen(screen, confirmPressed);

        if (screen == Screen::Title) {
            titleScreen.update(GetFrameTime());
        }

        BeginDrawing();
        switch (screen) {
        case Screen::Title:
            drawTitleScreen(titleScreen);
            break;
        case Screen::Playing:
            ClearBackground(BLACK); // the match is empty for now
            break;
        }
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
