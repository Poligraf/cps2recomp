// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Nemo: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the game plays them: 0070F4 has a stage's own, and the ladder movie
// goes through the others. Four are among the effects' numbers.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0x70;
    g.songEntry = 2;
    g.songs = {
        {0x00, "story", "The Story"},
        {0x03, "stage_1", "Stage 1: King Morpheus"},
        {0x0A, "stage_1_boss", "Stage 1's Boss"},
        {0x01, "stage_2", "Stage 2: Slumber Land"},
        {0x1C, "stage_2_boss", "Stage 2's Boss"},
        {0x05, "stage_3", "Stage 3: Big Balloon"},
        {0x0C, "stage_3_boss", "Stage 3's Boss"},
        {0x06, "stage_4", "Stage 4: Police Station"},
        {0x65, "cells", "The Cells (Stage 4)"},
        {0x0D, "stage_4_boss", "Stage 4's Boss"},
        {0x14, "nightmare_gate", "The Gate of Nightmare Land"},
        {0x07, "stage_5", "Stage 5: Nightmare Land"},
        {0x6E, "ground_shakes", "The Ground Shakes (Stage 5)"},
        {0x0E, "stage_5_boss", "Stage 5's Boss"},
        {0x08, "stage_6", "Stage 6: Nightmare Castle"},
        {0x0F, "stage_6_boss", "Stage 6's Boss"},
        {0x09, "stage_7", "Stage 7: Nightmare King"},
        {0x10, "last_boss", "The Nightmare King"},
        {0x16, "stage_clear", "Stage Clear", true},
        {0x5D, "ending", "Ending"},
        {0x5C, "awake", "Awake"},
        {0x19, "name", "A Name for the Ranking"},
        {0x18, "name_done", "The Name Given", true},
    };
}

} // namespace cps2recomp
