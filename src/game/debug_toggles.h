#pragma once

// What is shown in the debug scene: each thing can be switched on and off
// with its own key, to clear the view while trying an element out.
// Hiding a thing only hides it: the boundary sphere, for one, keeps the
// player inside even when it is not drawn.
// Every element under test that arrives later adds its own switch here.
struct DebugToggles {
    bool boundsSphere = true; // key 1
    bool centreMarker = true; // key 2
    bool infoPanel = true;    // key 3
    bool distantStars = true; // key 4
};
