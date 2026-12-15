#pragma once

// What is shown in the debug scene: each thing can be switched on and off
// in the options menu (Esc, then "Opzioni"), to clear the view while trying
// an element out. They are the user's settings: R does not change them.
// Hiding a thing only hides it: the boundary sphere, for one, keeps the
// player inside even when it is not drawn.
// Every element under test that arrives later adds its own switch here, and
// its entry in src/game/options_menu.
struct DebugToggles {
    bool boundsSphere = true; // "Sfera dei confini"
    bool centreMarker = true; // "Riferimento al centro"
    bool infoPanel = true;    // "Pannello informazioni"
    bool distantStars = true; // "Stelle lontane"
};
