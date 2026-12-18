#pragma once

#include "menu.h"
#include "space_map.h"

#include <vector>

// What happened on the choice of the map in one frame.
enum class MapChoice {
    None,   // nothing chosen yet
    Chosen, // Enter: the debug scene opens in this map
    Back,   // Esc: back to the title
};

// The menu behind "Debug" (Federico's decision, NDS-METEOR-109): "DEBUG" and
// one entry for each map that can be tried, over the stars of the title. The
// first, "Test", is the test bench of the elements; every map made has its
// own.
// Plain C++: no raylib here, so it can be tested without a window.
class MapsScreen {
public:
    static constexpr const char* headingText = "DEBUG";

    // The maps to choose from, in order (src/game/space_map, debugMaps).
    explicit MapsScreen(std::vector<SpaceMap> maps);

    // Passes this frame's keys to the menu. The map chosen last stays
    // selected the next time.
    MapChoice update(const MenuInput& input);

    // The map selected now, the one chosen once Enter is pressed.
    const SpaceMap& selected() const;
    const Menu& menu() const;

private:
    std::vector<SpaceMap> maps_;
    Menu menu_;
};
