#include <catch2/catch_test_macros.hpp>

#include "game/debug_scene.h"

#include <string>

TEST_CASE("the debug scene says what it is")
{
    REQUIRE(std::string(DebugScene::labelText) == "SCENA DI DEBUG");
}
