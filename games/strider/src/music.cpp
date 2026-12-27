// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Strider: the custom soundtrack's songs (docs/SOUNDTRACK.md), by the names the game's own sound test (07291C) has for
// them; the third and the fourth stage in the order they are played, which its names have the other way round.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x0DD1;
    g.songCount = 0x30;
    g.songEntry = 2;
    g.musicBelow = 0x24;
    g.songs = {
        {0x00, "stage_1_1", "Stage 1: Part 1"},
        {0x01, "stage_1_2", "Stage 1: Part 2"},
        {0x02, "stage_1_3", "Stage 1: Part 3"},
        {0x03, "stage_1_4", "Stage 1: Part 4"},
        {0x04, "stage_1_middle_boss", "Stage 1: Middle Boss"},
        {0x05, "stage_1_boss", "Stage 1: Boss"},
        {0x06, "stage_2_boss", "Stage 2: Boss"},
        {0x07, "stage_2_1", "Stage 2: Part 1"},
        {0x08, "stage_2_2", "Stage 2: Part 2"},
        {0x09, "stage_2_3", "Stage 2: Part 3"},
        {0x0A, "stage_4_opening", "Stage 4: Opening"},
        {0x0B, "stage_4_1", "Stage 4: Part 1"},
        {0x0C, "stage_4_2", "Stage 4: Part 2"},
        {0x0D, "stage_4_boss", "Stage 4: Boss"},
        {0x0E, "game_over", "Game Over"},
        {0x0F, "grandmaster_beaten", "Grandmaster Beaten"},
        {0x10, "stage_2_boss_2", "Stage 2: Boss 2"},
        {0x11, "stage_1_scene", "Stage 1: Scene Before It"},
        {0x12, "stage_2_scene", "Stage 2: Scene Before It"},
        {0x13, "stage_4_scene", "Stage 4: Scene Before It"},
        {0x14, "credit_in", "Credit In"},
        {0x15, "continue", "Continue"},
        {0x16, "stage_4_second_part", "Stage 4: Second Part"},
        {0x17, "stage_4_third_part", "Stage 4: Third Part"},
        {0x18, "stage_3_1", "Stage 3: Part 1"},
        {0x19, "stage_3_2", "Stage 3: Part 2"},
        {0x1A, "stage_3_boss", "Stage 3: Boss"},
        {0x1B, "stage_5_1", "Stage 5: Part 1"},
        {0x1C, "stage_5_2", "Stage 5: Part 2"},
        {0x1D, "stage_5_boss", "Stage 5: Boss"},
        {0x1E, "stage_3_scene", "Stage 3: Scene Before It"},
        {0x1F, "stage_5_scene", "Stage 5: Scene Before It"},
        {0x20, "stage_cleared", "Stage Cleared"},
        {0x21, "ending", "Ending"},
        {0x22, "ranking", "Ranking"},
        {0x23, "time_over", "Time Over"},
    };
}

} // namespace cps2recomp
