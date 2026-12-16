#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "game/mission_notice.h"

#include <string>

using Catch::Matchers::WithinAbs;

TEST_CASE("the notice says Missione aggiornata! and is hidden until it starts")
{
    REQUIRE(std::string(mission_notice::text) == "Missione aggiornata!");
    MissionNotice notice;
    REQUIRE(notice.phase() == NoticePhase::Hidden);
    notice.update(1.0f);
    REQUIRE(notice.phase() == NoticePhase::Hidden);
    REQUIRE(notice.textOpacity() == 0.0f);
}

TEST_CASE("the writing fades in, shows for a moment, then the ball flies and the notice is gone")
{
    using namespace mission_notice;
    MissionNotice notice;
    notice.start();
    REQUIRE(notice.phase() == NoticePhase::Writing);
    REQUIRE(notice.textOpacity() == 0.0f);

    notice.update(fadeInSeconds / 2.0f);
    REQUIRE_THAT(notice.textOpacity(), WithinAbs(0.5f, 1e-5));
    notice.update(fadeInSeconds);
    REQUIRE(notice.textOpacity() == 1.0f);

    notice.update(showSeconds); // past the writing
    REQUIRE(notice.phase() == NoticePhase::Flying);
    REQUIRE(notice.textOpacity() == 0.0f);

    notice.update(flySeconds);
    REQUIRE(notice.phase() == NoticePhase::Hidden);
}

TEST_CASE("the ball starts and arrives gently, halfway at half time")
{
    using namespace mission_notice;
    MissionNotice notice;
    notice.start();
    notice.update(showSeconds);
    REQUIRE(notice.phase() == NoticePhase::Flying);
    REQUIRE_THAT(notice.flight(), WithinAbs(0.0f, 1e-5));

    notice.update(flySeconds * 0.1f);
    const float early = notice.flight();
    REQUIRE(early < 0.1f); // slow off the mark
    notice.update(flySeconds * 0.4f);
    REQUIRE_THAT(notice.flight(), WithinAbs(0.5f, 1e-4));
    notice.update(flySeconds * 0.4f);
    REQUIRE(notice.flight() > 0.9f);
    REQUIRE(notice.flight() <= 1.0f);
}

TEST_CASE("a new notice starts again from the writing, and stop hides it")
{
    MissionNotice notice;
    notice.start();
    notice.update(mission_notice::showSeconds + 0.1f);
    REQUIRE(notice.phase() == NoticePhase::Flying);
    notice.start();
    REQUIRE(notice.phase() == NoticePhase::Writing);
    REQUIRE(notice.textOpacity() == 0.0f);
    notice.stop();
    REQUIRE(notice.phase() == NoticePhase::Hidden);
}

TEST_CASE("the ball goes from where the writing was to the panel")
{
    const ScreenPoint from{640.0f, 300.0f};
    const ScreenPoint to{40.0f, 40.0f};
    REQUIRE_THAT(noticeBallAt(from, to, 0.0f).x, WithinAbs(640.0f, 1e-4));
    REQUIRE_THAT(noticeBallAt(from, to, 1.0f).y, WithinAbs(40.0f, 1e-4));
    const ScreenPoint half = noticeBallAt(from, to, 0.5f);
    REQUIRE_THAT(half.x, WithinAbs(340.0f, 1e-4));
    REQUIRE_THAT(half.y, WithinAbs(170.0f, 1e-4));
}
