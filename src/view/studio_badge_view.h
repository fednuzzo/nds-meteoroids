#pragma once

#include "game/ui_scale.h"

#include <filesystem>

// The studio's badge in the bottom-left corner of the title screen: the
// logo (the only image of the game, ADR-11), the studio's name and, smaller,
// its website.

// Reads the logo from `file`: after InitWindow(). If the file is missing or
// cannot be read, the badge shows its text alone.
void loadStudioLogo(const std::filesystem::path& file);
// Lets the logo go: before CloseWindow().
void unloadStudioLogo();

// Draws the badge, sized by `scale` (ADR-9). Call it between BeginDrawing()
// and EndDrawing(), after the title screen.
void drawStudioBadge(const UiScale& scale);
