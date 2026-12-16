#include "menu.h"

#include <utility>

Menu::Menu(std::vector<std::string> entries)
    : entries_(std::move(entries))
{
}

std::optional<std::size_t> Menu::update(const MenuInput& input)
{
    if (entries_.empty()) {
        return std::nullopt;
    }

    const std::size_t count = entries_.size();
    if (input.down) {
        selected_ = (selected_ + 1) % count;
    }
    if (input.up) {
        selected_ = (selected_ + count - 1) % count;
    }

    if (input.confirm) {
        return selected_;
    }
    return std::nullopt;
}

const std::vector<std::string>& Menu::entries() const
{
    return entries_;
}

std::size_t Menu::selectedIndex() const
{
    return selected_;
}

void Menu::setEntry(std::size_t index, std::string text)
{
    if (index < entries_.size()) {
        entries_[index] = std::move(text);
    }
}

void Menu::selectFirst()
{
    selected_ = 0;
}

void Menu::select(std::size_t index)
{
    if (index < entries_.size()) {
        selected_ = index;
    }
}
