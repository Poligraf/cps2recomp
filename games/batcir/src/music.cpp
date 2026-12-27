// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Battle Circuit: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h). The sound program keeps a
// table of its songs at 0x9006, four bytes a song, after a word of how many there are (0x59A); a song whose data starts
// with a 0 is music.
#include "batcir.h"

namespace cps2recomp {

void RegisterMusic() {
    TheGame().songTable = 0x9006;
    TheGame().songCount = 0x59A;
    // Found by playing (CPS2RECOMP_SOUNDTRACK_LOG, with pictures where each starts): the show twice round, and a game
    // with made-up play through the first stage, the shop and into the second. Those not heard yet are not listed.
    TheGame().songs = {
        {0x21, "ranking", "The ranking"},
        {0x2E, "notices", "Capcom's and QSound's notices"},
        {0x1A, "story", "The story: the stolen disk and the bounty hunters"},
        {0x1B, "demonstration_1b", "The show's first demonstration fight, after the title"},
        {0x1C, "player_select", "Player select"},
        {0x25, "stage_1_opening", "Stage 1's opening: the ship"},
        {0x0C, "stage_1", "Stage 1"},
        {0x1E, "boss_beaten", "A boss beaten, the stage's end"},
        {0x15, "between_stages", "Between the stages: the office"},
        {0x1F, "shop", "The shop: SELECT YOUR UPGRADE SOFT"},
        {0x01, "stage_2", "Stage 2: the disco"},
        {0x02, "demonstration_02", "A demonstration fight's (a later stage's, not heard in play yet)"},
        {0x08, "demonstration_08", "A demonstration fight's (a later stage's, not heard in play yet)"},
        {0x06, "demonstration_06", "A demonstration fight's (a later stage's, not heard in play yet)"},
    };
}

} // namespace cps2recomp
