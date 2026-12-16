#include "briefing.h"

#include <utility>

Briefing tutorialBriefing()
{
    return {
        "Congratulazioni!",
        "Sei stato arruolato nella Pattuglia di Difesa dai Meteoroidi (PDM). "
        "Il numero di meteoroidi nel nostro settore è in aumento, e dobbiamo "
        "collaudare la tua navetta prima che lo sciame di meteore si "
        "intensifichi. Sali a bordo della NDS88 e prendi dimestichezza con i "
        "comandi!",
    };
}

BriefingScreen::BriefingScreen(Briefing briefing)
    : briefing_(std::move(briefing))
    , menu_({startEntry})
{
}

bool BriefingScreen::update(const MenuInput& input)
{
    if (input.back) {
        return false; // no way back from a briefing
    }
    return menu_.update(input).has_value();
}

const Briefing& BriefingScreen::briefing() const
{
    return briefing_;
}

const Menu& BriefingScreen::menu() const
{
    return menu_;
}
