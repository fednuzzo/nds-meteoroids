#include <catch2/catch_test_macros.hpp>

#include "game/briefing.h"

#include <string>
#include <vector>

TEST_CASE("the tutorial's briefing says Congratulazioni! and Federico's text")
{
    const Briefing briefing = tutorialBriefing();
    REQUIRE(briefing.title == "Congratulazioni!");
    REQUIRE(briefing.text
        == "Sei stato arruolato nella Pattuglia di Difesa dai Meteoroidi (PDM). Il numero di "
           "meteoroidi nel nostro settore è in aumento, e dobbiamo collaudare la tua navetta "
           "prima che lo sciame di meteore si intensifichi. Sali a bordo della NDS88 e prendi "
           "dimestichezza con i comandi!");
}

TEST_CASE("the briefing has only Inizia missione, and Enter starts the mission")
{
    BriefingScreen screen(tutorialBriefing());
    REQUIRE(screen.menu().entries() == std::vector<std::string>{"Inizia missione"});

    REQUIRE_FALSE(screen.update(MenuInput{}));
    MenuInput enter;
    enter.confirm = true;
    REQUIRE(screen.update(enter));
}

TEST_CASE("Esc does nothing on the briefing: there is no way back")
{
    BriefingScreen screen(tutorialBriefing());
    MenuInput esc;
    esc.back = true;
    REQUIRE_FALSE(screen.update(esc));
}

TEST_CASE("the tutorial's debriefing says Addestramento completato!")
{
    const Briefing debriefing = tutorialDebriefing();
    REQUIRE(debriefing.title == "Addestramento completato!");
    REQUIRE_FALSE(debriefing.text.empty());
}

TEST_CASE("the debriefing has only Torna al titolo, and Esc does nothing")
{
    BriefingScreen screen(tutorialDebriefing(), BriefingScreen::backToTitleEntry);
    REQUIRE(screen.menu().entries() == std::vector<std::string>{"Torna al titolo"});

    MenuInput esc;
    esc.back = true;
    REQUIRE_FALSE(screen.update(esc));
    MenuInput enter;
    enter.confirm = true;
    REQUIRE(screen.update(enter));
}
