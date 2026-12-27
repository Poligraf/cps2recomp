// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Willow: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the game plays them: 007878 has a stage's own, and the ladder
// movie goes through most of the others. The number alone tells music from effects, whose sounds are asked for from 20 on.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x0E70;
    g.songCount = 0x20;
    g.songEntry = 2;
    g.musicBelow = 0x20;
    g.songs = {
        {0x12, "map", "The Map"},
        {0x13, "stage_1", "Stage 1: Crossroad"},
        {0x00, "stage_1_again", "Stage 1, Gone on With"},
        {0x01, "stage_1_boss", "The Beast of the Crossroad"},
        {0x02, "stage_2", "Stage 2: Cherlindrea's Forest"},
        {0x03, "wagon", "The Wagon Ride (Stage 2)"},
        {0x04, "stage_3", "Stage 3: Fin Raziel's Island"},
        {0x05, "boat", "The Boat (Stage 3)"},
        {0x06, "stage_3_boss", "The Wizard of the Island"},
        {0x07, "stage_4", "Stage 4: Sorsha's Camp"},
        {0x09, "cave", "The Cave (Stage 4)"},
        {0x08, "sled", "The Sled Ride (Stage 4)"},
        {0x0A, "stage_5", "Stage 5: Tir Asleen Castle"},
        {0x0B, "stage_5_boss", "The Two-Headed Dragon"},
        {0x0C, "stage_6", "Stage 6: Nockmaar Castle"},
        {0x0E, "kael", "General Kael"},
        {0x0D, "tower", "The Tower (Stage 6)"},
        {0x0F, "bavmorda", "Queen Bavmorda"},
        {0x10, "stage_clear", "Stage Clear", true},
        {0x1B, "shop", "The Shop"},
        {0x1D, "ending", "Ending"},
        {0x14, "game_over", "Game Over", true},
        {0x15, "continue", "Continue?"},
        {0x18, "name", "A Name for the Ranking"},
        {0x16, "name_done", "The Name Given", true},
    };
}

} // namespace cps2recomp
