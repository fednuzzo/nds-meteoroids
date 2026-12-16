#include <catch2/catch_test_macros.hpp>

#include "game/text_wrap.h"

#include <string>
#include <vector>

namespace {

// Every character ten pixels wide, as a stand-in for the game's font.
int tenPerCharacter(const std::string& text)
{
    return static_cast<int>(text.size()) * 10;
}

} // namespace

TEST_CASE("text that fits stays on one line")
{
    REQUIRE(wrapWords("Guardati intorno", 300, tenPerCharacter)
        == std::vector<std::string>{"Guardati intorno"});
}

TEST_CASE("text too wide breaks between words, no line wider than allowed")
{
    const std::vector<std::string> lines =
        wrapWords("Individua i 4 indicatori muovendo il mouse", 200, tenPerCharacter);
    REQUIRE(lines == std::vector<std::string>{"Individua i 4", "indicatori muovendo", "il mouse"});
    for (const std::string& line : lines) {
        REQUIRE(tenPerCharacter(line) <= 200);
    }
}

TEST_CASE("a word wider than a line stands alone")
{
    REQUIRE(wrapWords("a supercalifragilistico b", 100, tenPerCharacter)
        == std::vector<std::string>{"a", "supercalifragilistico", "b"});
}

TEST_CASE("runs of spaces count as one, and empty text gives no lines")
{
    REQUIRE(wrapWords("  Sali   a bordo  ", 1000, tenPerCharacter)
        == std::vector<std::string>{"Sali a bordo"});
    REQUIRE(wrapWords("", 1000, tenPerCharacter).empty());
    REQUIRE(wrapWords("   ", 1000, tenPerCharacter).empty());
}
