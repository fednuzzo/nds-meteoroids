#pragma once

#include "menu.h"
#include "starfield.h"

// What the player chose on the title screen in one frame.
enum class TitleChoice {
    None,      // nothing chosen yet
    NewCampaign, // "Nuova campagna": choose the level, then the first mission
    OpenDebug,   // "Debug": choose the map, then the debug scene
    OpenOptions, // "Opzioni": open the options over the title
    Quit,        // "Esci": close the game
};

// The state of the title screen: the stars flying behind the title and the
// menu under it. Plain C++: no raylib here, so it can be tested without a
// window. How it looks is drawn in src/view/title_screen_view.
class TitleScreen {
public:
    static constexpr const char* titleText = "METEOROIDS";
    static constexpr const char* newCampaignEntry = "Nuova campagna";
    static constexpr const char* debugEntry = "Debug";
    static constexpr const char* optionsEntry = "Opzioni";
    static constexpr const char* quitEntry = "Esci";

    static constexpr int starCount = 300;

    explicit TitleScreen(unsigned int seed);

    // Advances the screen by `seconds` (the stars move) and passes this
    // frame's keys to the menu. Returns what the player chose, if anything.
    // Esc does nothing here: the game is left with "Esci".
    TitleChoice update(float seconds, const MenuInput& input);

    const Menu& menu() const;
    const Starfield& starfield() const;

private:
    Menu menu_;
    Starfield starfield_;
};
