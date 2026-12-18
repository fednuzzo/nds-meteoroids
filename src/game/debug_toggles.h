#pragma once

// What is shown in the debug scene: each thing can be switched on and off
// in the options menu (Esc, then "Opzioni"), to clear the view while trying
// an element out. They are the user's settings: R does not change them, and
// they are saved to a file (src/game/settings) for the next time.
// Hiding a thing only hides it: the boundary sphere, for one, keeps the
// player inside even when it is not drawn.
// Every element under test that arrives later adds its own switch here, and
// its entry in src/game/options_menu and its name in src/game/settings.
struct DebugToggles {
    bool boundsSphere = true; // "Sfera dei confini"
    bool centreMarker = true; // "Riferimento al centro"
    bool infoPanel = true;    // "Pannello informazioni"
    bool distantStars = true; // "Stelle lontane"
    bool sun = true;          // "Sole": the sun is hidden, its light stays
    bool planets = true;      // "Pianeti"
    bool ship = true;         // "Navetta"
    bool aim = true;          // "Mirino": the reticle
    bool buoys = true;        // "Boe": the tutorial's markers
    bool objectives = true;   // "Obiettivi": the objectives' panel
    bool wind = true;         // "Vento": the streaks that stream past

    // Equal only if every switch is the same.
    bool operator==(const DebugToggles&) const = default;
};
