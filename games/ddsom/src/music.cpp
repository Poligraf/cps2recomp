// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dungeons & Dragons: Shadow over Mystara: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h).
// The sound program keeps a table of its songs at 0x9006, four bytes a song, after a word of how many there are (0x490);
// a song whose data starts with a 0 is music.
#include "ddsom.h"

namespace cps2recomp {

void RegisterMusic() {
    TheGame().songTable = 0x9006;
    TheGame().songCount = 0x490;
    // Found by playing: the show, and a game from its start with the cheats and made-up play (CPS2RECOMP_SOUNDTRACK_LOG),
    // and --music-test (with the test switch held) for the ones the board plays once (`true`). A song heard in more than
    // one place is named by the first. Those not heard yet are listed by their numbers only.
    TheGame().songs = {
        {0x06, "opening", "The show's opening: the dragon's hoard"},
        {0x02, "player_select", "Player select"},
        {0x2A, "stage_title", "A stage's title and its first words (Stage 1: Descent from the Broken Lands)"},
        {0x08, "broken_lands", "Stage 1: the Broken Lands"},
        {0x03, "boss_beaten", "A boss beaten, the stage's end"},
        {0x0E, "village", "The village"},
        {0x05, "continue", "Continue?"},
        {0x20, "village_night", "The village at night, after a stage"},
        {0x04, "the_captain", "The captain's words, after the village"},
        {0x2B, "on_the_road", "Before the next stage (after the captain's words)"},
        {0x0D, "dark_warrior", "The cliff road, and the Dark Warrior"},
        {0x23, "stage_23", "A later stage (heard after the cliff road)"},
        {0x3A, "fanfare_3a", "A piece the board plays once (where is not known yet)", true},
    };
}

} // namespace cps2recomp
