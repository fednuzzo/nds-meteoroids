#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/now_playing.h"

#include <string>

using Catch::Matchers::WithinAbs;

TEST_CASE("the title's track is Future 8bit by boons_freak")
{
    REQUIRE(std::string(titleTrack.title) == "Future 8bit");
    REQUIRE(std::string(titleTrack.author) == "boons_freak");
    REQUIRE(std::string(titleTrack.file) == "assets/music/boons-freak-future-8bit.mp3");
}

TEST_CASE("the game's track is Retro Music by kulakovka")
{
    REQUIRE(std::string(inGameTrack.title) == "Retro Music");
    REQUIRE(std::string(inGameTrack.author) == "kulakovka");
    REQUIRE(std::string(inGameTrack.file) == "assets/music/kulakovka-retro-music.mp3");
    REQUIRE(backgroundMusicVolume > 0.0f);
    REQUIRE(backgroundMusicVolume <= 1.0f);
}

TEST_CASE("the title's screens play the title's track, the game's scenes the game's")
{
    REQUIRE(&trackFor(Screen::Title) == &titleTrack);
    REQUIRE(&trackFor(Screen::ChooseDifficulty) == &titleTrack);
    REQUIRE(&trackFor(Screen::ChooseMap) == &titleTrack);
    REQUIRE(&trackFor(Screen::Briefing) == &titleTrack);
    REQUIRE(&trackFor(Screen::Debriefing) == &titleTrack);
    REQUIRE(&trackFor(Screen::Mission) == &inGameTrack);
    REQUIRE(&trackFor(Screen::Debug) == &inGameTrack);
}

TEST_CASE("the note is hidden until the track starts")
{
    const NowPlayingBanner banner;
    REQUIRE_FALSE(banner.isVisible());
    REQUIRE_THAT(banner.alpha(), WithinAbs(0.0, 1e-6));
}

TEST_CASE("the note is fully shown for five seconds, then fades in one")
{
    NowPlayingBanner banner;
    banner.show();
    REQUIRE(banner.isVisible());
    REQUIRE_THAT(banner.alpha(), WithinAbs(1.0, 1e-6));

    banner.update(4.9f);
    REQUIRE_THAT(banner.alpha(), WithinAbs(1.0, 1e-6));

    banner.update(0.6f); // 5.5 s: halfway through the fade
    REQUIRE(banner.isVisible());
    REQUIRE_THAT(banner.alpha(), WithinAbs(0.5, 1e-4));

    banner.update(0.6f); // 6.1 s: gone
    REQUIRE_FALSE(banner.isVisible());
    REQUIRE_THAT(banner.alpha(), WithinAbs(0.0, 1e-6));

    banner.update(100.0f); // stays gone
    REQUIRE_FALSE(banner.isVisible());
}

TEST_CASE("the note comes back when the track starts again")
{
    NowPlayingBanner banner;
    banner.show();
    banner.update(10.0f);
    REQUIRE_FALSE(banner.isVisible());

    banner.show();
    REQUIRE(banner.isVisible());
    REQUIRE_THAT(banner.alpha(), WithinAbs(1.0, 1e-6));
}

TEST_CASE("the track has started again only when its play time goes back")
{
    REQUIRE(trackStartedAgain(158.9f, 0.1f));
    REQUIRE_FALSE(trackStartedAgain(10.0f, 10.02f));
    REQUIRE_FALSE(trackStartedAgain(10.0f, 10.0f));
    REQUIRE_FALSE(trackStartedAgain(0.0f, 0.0f));
}
