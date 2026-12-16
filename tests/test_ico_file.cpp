#include "game/ico_file.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <vector>

namespace {

std::uint32_t wordAt(const std::vector<std::uint8_t>& bytes, std::size_t at)
{
    return static_cast<std::uint32_t>(bytes[at]) | (static_cast<std::uint32_t>(bytes[at + 1]) << 8u);
}

std::uint32_t longAt(const std::vector<std::uint8_t>& bytes, std::size_t at)
{
    return wordAt(bytes, at) | (wordAt(bytes, at + 2) << 16u);
}

} // namespace

TEST_CASE("an icon file starts with a header that counts its pictures")
{
    const std::vector<std::uint8_t> file = makeIcoFile({{16, {1, 2, 3}}, {32, {4, 5}}});
    REQUIRE(wordAt(file, 0) == 0);
    REQUIRE(wordAt(file, 2) == 1);
    REQUIRE(wordAt(file, 4) == 2);
}

TEST_CASE("each picture has an entry with its size and where its bytes are")
{
    const std::vector<std::uint8_t> file = makeIcoFile({{16, {1, 2, 3}}, {256, {4, 5}}});
    REQUIRE(file.size() == 6 + 2 * 16 + 3 + 2);

    // The first entry, right after the header.
    REQUIRE(file[6] == 16);
    REQUIRE(file[7] == 16);
    REQUIRE(wordAt(file, 6 + 4) == 1);
    REQUIRE(wordAt(file, 6 + 6) == 32);
    REQUIRE(longAt(file, 6 + 8) == 3);
    REQUIRE(longAt(file, 6 + 12) == 38);

    // The second: a side of 256 is written as 0, and its bytes follow the first's.
    REQUIRE(file[22] == 0);
    REQUIRE(file[23] == 0);
    REQUIRE(longAt(file, 22 + 8) == 2);
    REQUIRE(longAt(file, 22 + 12) == 41);
}

TEST_CASE("the pictures follow the entries, in order")
{
    const std::vector<std::uint8_t> file = makeIcoFile({{16, {1, 2, 3}}, {32, {4, 5}}});
    REQUIRE(std::vector<std::uint8_t>(file.begin() + 38, file.end())
        == std::vector<std::uint8_t>{1, 2, 3, 4, 5});
}
