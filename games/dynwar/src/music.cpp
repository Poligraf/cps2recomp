// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dynasty Wars: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the game plays them: a routine for each (001110 and on),
// and the tables that have a stage's own (0011F0).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x0E5B;
    g.songCount = 0x20;
    g.songEntry = 2;
    g.musicBelow = 0x20;
    g.songs = {
        {0x01, "one_or_two_players", "One Player or Two"},
        {0x15, "heroes", "The Choice of a Hero"},
        {0x02, "stage_1", "Stage 1: Da Xing Shan"},
        {0x05, "stage_2", "Stage 2: Tie Men Sha"},
        {0x03, "stage_3", "Stage 3: Tong Men Gu"},
        {0x04, "stage_4", "Stage 4: Fan Shui Guan"},
        {0x06, "stage_5", "Stage 5: Hu Shou Guan"},
        {0x07, "stage_6", "Stage 6: Luo Yang"},
        {0x08, "stage_7", "Stage 7: Nong Gang Chang"},
        {0x09, "stage_8", "Stage 8: Tsu Hong Chang"},
        {0x17, "before_stage_4", "Before Stage 4"},
        {0x0A, "general", "A General"},
        {0x0B, "ambush", "The Last General Appears (Stages 7 and 8)"},
        {0x0C, "castle", "In Thung Chok's Castle (Stage 8)"},
        {0x0D, "last_battles", "The Last Battles"},
        {0x16, "level_up", "A Level Up", true},
        {0x10, "stage_clear", "Stage Clear", true},
        {0x1C, "stage_2_clear", "Stage 2 Clear", true},
        {0x0E, "stage_3_clear", "Stage 3 Clear", true},
        {0x0F, "victory", "Victory", true},
        {0x14, "continue", "Continue?"},
        {0x11, "game_over", "Game Over"},
        {0x12, "ending", "Ending"},
        {0x13, "staff", "Staff"},
        {0x18, "name", "A Name for the Ranking"},
        {0x19, "ranking", "The Best Score"},
    };
}

} // namespace cps2recomp
