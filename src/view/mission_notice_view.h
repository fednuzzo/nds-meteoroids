#pragma once

#include "game/mission_notice.h"
#include "game/ui_scale.h"

// Draws the notice of a new objective (src/game/mission_notice): first
// "Missione aggiornata!" in yellow, centred above the reticle at `reticle`;
// then a small glowing yellow ball flying from there to `panel`, where the
// objectives' panel shows the new objective. Nothing while it is hidden.
void drawMissionNotice(const MissionNotice& notice, ScreenPoint reticle, ScreenPoint panel,
    const UiScale& scale);
