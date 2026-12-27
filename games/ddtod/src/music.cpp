// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dungeons & Dragons: Tower of Doom: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h). The
// sound program keeps a table of its songs at 0x9006, four bytes a song, after a word of how many there are (0x24E); a
// song whose data starts with a 0 is music.
#include "ddtod.h"

namespace cps2recomp {

void RegisterMusic() {
    TheGame().songTable = 0x9006;
    TheGame().songCount = 0x24E;
    // Found by playing: attract mode (with demo sound on), a game from its start with the cheats and made-up play, a
    // TIME OVER and its continue (CPS2RECOMP_SOUNDTRACK_LOG), and --music-test (with the test switch held) for the ones
    // the board plays once (`true`). The stages are named by what they show, as the game names none of them on screen. A
    // song heard in more than one place is named by the first. Those not heard yet are listed by their numbers only.
    TheGame().songs = {
        {0x25, "opening", "The show's opening, under the warning and the notices", true},
        {0x01, "player_select", "Player select"},
        {0x02, "inn", "The names, and the night at the inn before the journey"},
        {0x0A, "forest_road", "The first stage: the road through the forest"},
        {0x0F, "boss", "A boss fight (the first stage's, and the forest's)"},
        {0x1D, "after_the_stage", "After a stage: the words with those who were saved"},
        {0x08, "caves", "The caves (and the third demonstration)"},
        {0x11, "boss_2", "A boss fight (in the caves, and in two demonstrations)"},
        {0x14, "canyon", "The red canyon"},
        {0x04, "results", "A stage's results: the bonus for the time it took"},
        {0x1B, "shop_door", "Into the shop", true},
        {0x06, "shop", "The shop"},
        {0x0B, "forest", "The deep forest"},
        {0x0C, "demonstration_1", "A later stage (the first demonstration)"},
        {0x10, "demonstration_1_later", "Further on in the first demonstration"},
        {0x12, "demonstration_2", "A later stage (the second demonstration)"},
        {0x0E, "demonstration_4", "A later stage (the fourth demonstration)"},
        {0x03, "continue", "Continue?"},
        {0x05, "game_over", "Game over", true},
        {0x1C, "fanfare_1c", "A short piece the board plays once (where is not known yet)", true},
    };
}

} // namespace cps2recomp
