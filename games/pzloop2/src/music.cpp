// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puzz Loop 2: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the game plays them.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x9002;
    g.songCount = 0x97;
    g.songs = {
        {0x1A, "opening", "The Opening"},
        {0x16, "title", "The Title"},
        {0x01, "mode_select", "Mode Select (and the choice of a course)"},
        {0x18, "ready", "Ready", true},
        {0x06, "play_1", "A Stage, the first of its two tunes (the game draws which)"},
        {0x0B, "play_2", "A Stage, the second of its two tunes"},
        {0x0F, "danger", "The Balls Are Near the Middle"},
        {0x12, "stage_clear", "Stage Clear (and a target reached, and a match won)", true},
        {0x10, "round_over", "A Round of Versus Won", true},
        {0x17, "all_clear", "The Last Stage Clear", true},
        {0x15, "ending", "The Ending"},
        {0x0E, "continue", "Continue?"},
        {0x13, "result", "The Result"},
        {0x14, "name_entry", "Name Entry"},
        {0x11, "game_over", "Game Over", true},
        {0x02, "ranking", "The Ranking"},
    };
}

} // namespace cps2recomp
