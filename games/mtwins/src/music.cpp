// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Twins: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the game plays them: a round's own (00FA8C), and what the
// game's parts ask for (000ADC, with the song's number).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0x20;
    g.songEntry = 2;
    g.musicBelow = 0x20;
    g.songs = {
        {0x00, "world_map", "Your Name (and the World Map)"},
        {0x02, "round_1", "Round 1: the Earth"},
        {0x03, "round_2", "Round 2: the Heavens"},
        {0x04, "round_3", "Round 3: the Sea"},
        {0x05, "monster_castle", "Monster Castle Appears"},
        {0x19, "round_4_map", "Round 4: the Map"},
        {0x06, "round_4_1", "Round 4, Stage 1: Discovery of Monster Castle"},
        {0x07, "round_4_2", "Round 4, Stage 2: Invasion of Monster Castle"},
        {0x08, "round_4_3", "Round 4, Stage 3: Monster Castle's Dungeon"},
        {0x09, "round_4_4", "Round 4, Stage 4: into the Sky"},
        {0x0A, "round_4_5", "Round 4, Stage 5: Top of Monster Castle"},
        {0x0B, "round_5", "Round 5: Escape to Paradise"},
        {0x0D, "boss", "Boss"},
        {0x1E, "boss_wind_and_thunder", "Boss: Wind and Thunder (Round 2)"},
        {0x0F, "boss_clown", "Boss: the Clown"},
        {0x10, "tower_in_the_sky", "The Tower in the Heavens (Round 2)"},
        {0x16, "boss_beaten", "Boss Beaten", true},
        {0x1C, "sea_palace", "The Palace under the Sea (Round 3)", true},
        {0x0E, "round_clear", "Round Clear", true},
        {0x1A, "down", "A Twin Is Down", true},
        {0x12, "continue", "Continue?"},
        {0x18, "epilogue", "Epilogue"},
        {0x1F, "staff", "Staff"},
        {0x11, "ending", "The End"},
        {0x13, "ranking", "Your Ranking"},
    };
}

} // namespace cps2recomp
