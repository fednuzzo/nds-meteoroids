#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// The keys a menu listens to, as pressed in one frame.
struct MenuInput {
    bool up = false;      // arrow up: the entry above
    bool down = false;    // arrow down: the entry below
    bool confirm = false; // Enter: choose the selected entry
    bool back = false;    // Esc: leave the menu (the owner decides what that means)
};

// A list of entries, one of them selected: the building block of every menu
// in the game (title, pause, options).
// Plain C++: no raylib here, so it can be tested without a window. How a
// menu looks is drawn in src/view/menu_view.
class Menu {
public:
    explicit Menu(std::vector<std::string> entries);

    // Moves the selection with the arrows, wrapping round at both ends.
    // Returns the index of the entry chosen with Enter in this frame, if any.
    std::optional<std::size_t> update(const MenuInput& input);

    const std::vector<std::string>& entries() const;
    std::size_t selectedIndex() const;

    // Changes the text of one entry, for entries that show a state (ON/OFF).
    void setEntry(std::size_t index, std::string text);
    // Puts the selection back on the first entry.
    void selectFirst();
    // Puts the selection on the entry at `index`, if there is one.
    void select(std::size_t index);

private:
    std::vector<std::string> entries_;
    std::size_t selected_ = 0;
};
