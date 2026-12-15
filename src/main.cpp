#include "raylib.h"

// Opens the game window and keeps it black until the player presses Esc
// or closes the window. There is nothing to play yet.
int main()
{
    constexpr int windowWidth = 1280;
    constexpr int windowHeight = 720;

    InitWindow(windowWidth, windowHeight, "Meteoroids");
    SetTargetFPS(60);

    // WindowShouldClose() turns true on Esc or when the window is closed.
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(BLACK);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
