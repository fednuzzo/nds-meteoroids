#include "maps_screen.h"

#include <string>
#include <utility>

namespace {

std::vector<std::string> namesOf(const std::vector<SpaceMap>& maps)
{
    std::vector<std::string> names;
    for (const SpaceMap& map : maps) {
        names.push_back(map.name);
    }
    return names;
}

} // namespace

MapsScreen::MapsScreen(std::vector<SpaceMap> maps)
    : maps_(std::move(maps))
    , menu_(namesOf(maps_))
{
}

MapChoice MapsScreen::update(const MenuInput& input)
{
    if (input.back) {
        return MapChoice::Back;
    }
    return menu_.update(input) ? MapChoice::Chosen : MapChoice::None;
}

const SpaceMap& MapsScreen::selected() const
{
    return maps_[menu_.selectedIndex()];
}

const Menu& MapsScreen::menu() const
{
    return menu_;
}
