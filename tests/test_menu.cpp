#include <catch2/catch_test_macros.hpp>

#include "game/menu.h"

#include <optional>

namespace {

Menu threeEntries()
{
    return Menu({"Primo", "Secondo", "Terzo"});
}

MenuInput down()
{
    MenuInput input;
    input.down = true;
    return input;
}

MenuInput up()
{
    MenuInput input;
    input.up = true;
    return input;
}

MenuInput confirm()
{
    MenuInput input;
    input.confirm = true;
    return input;
}

} // namespace

TEST_CASE("a menu starts on its first entry")
{
    const Menu menu = threeEntries();
    REQUIRE(menu.entries().size() == 3);
    REQUIRE(menu.selectedIndex() == 0);
}

TEST_CASE("the arrows move the selection one entry at a time")
{
    Menu menu = threeEntries();

    menu.update(down());
    REQUIRE(menu.selectedIndex() == 1);
    menu.update(down());
    REQUIRE(menu.selectedIndex() == 2);
    menu.update(up());
    REQUIRE(menu.selectedIndex() == 1);
}

TEST_CASE("the selection wraps round at both ends")
{
    Menu menu = threeEntries();

    menu.update(up()); // above the first: the last
    REQUIRE(menu.selectedIndex() == 2);
    menu.update(down()); // below the last: the first
    REQUIRE(menu.selectedIndex() == 0);
}

TEST_CASE("Enter chooses the selected entry, and nothing else does")
{
    Menu menu = threeEntries();

    REQUIRE(menu.update(MenuInput{}) == std::nullopt);
    REQUIRE(menu.update(down()) == std::nullopt);

    MenuInput back;
    back.back = true;
    REQUIRE(menu.update(back) == std::nullopt);

    REQUIRE(menu.update(confirm()) == std::optional<std::size_t>(1));
}

TEST_CASE("an entry's text can change, and the selection can go back to the top")
{
    Menu menu = threeEntries();
    menu.update(down());

    menu.setEntry(1, "Secondo: OFF");
    REQUIRE(menu.entries()[1] == "Secondo: OFF");
    REQUIRE(menu.selectedIndex() == 1);

    menu.selectFirst();
    REQUIRE(menu.selectedIndex() == 0);
}

TEST_CASE("an empty menu chooses nothing")
{
    Menu menu({});
    REQUIRE(menu.update(confirm()) == std::nullopt);
    REQUIRE(menu.update(down()) == std::nullopt);
}

TEST_CASE("the selection can be put on a given entry, if there is one")
{
    Menu menu({"Facile", "Normale", "Difficile", "Estrema"});
    menu.select(2);
    REQUIRE(menu.selectedIndex() == 2);
    menu.select(9);
    REQUIRE(menu.selectedIndex() == 2);
}
