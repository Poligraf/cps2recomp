// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Forgotten Worlds: the custom soundtrack's songs (docs/SOUNDTRACK.md). The sound program has two tables, one in each of its banks
// (at 0DD0 and 8000), and the music is the numbers below 20. What each is, by who asks for it: a routine each from 000D34, the
// stages' own from 000D40, by the table at 00354C.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x0DD3;
    g.songCount = 0x54;
    g.songEntry = 2;
    g.musicBelow = 0x20;
    g.songs = {
        {0x00, "credit", "Credit In"},
        {0x01, "opening", "Opening"},
        {0x02, "stage_1", "Stage 1"},
        {0x03, "stage_2", "Stage 2"},
        {0x04, "stage_3", "Stage 3"},
        {0x05, "stage_4", "Stage 4"},
        {0x06, "stage_5", "Stage 5"},
        {0x07, "stage_6", "Stage 6 (and Tutankhamen)"},
        {0x08, "stage_7", "Stage 7"},
        {0x09, "stage_8", "Stage 8"},
        {0x0A, "stage_9", "Stage 9"},
        {0x0B, "boss", "Boss (Paramecium, Dust Dragon, Iceman)"},
        {0x0C, "boss_2", "Boss (God Rah, Centipede, Laidin and Whodin)"},
        {0x0D, "god_of_war", "God of War"},
        {0x0E, "bios", "Bios"},
        {0x0F, "bonus_zenny", "Bonus Zenny"},
        {0x12, "shop", "Shop"},
        {0x14, "ending", "Ending"},
        {0x10, "staff", "Staff"},
        {0x13, "game_over", "Game Over"},
    };
}

} // namespace cps2recomp
