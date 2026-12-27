// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Gulun.Pa!: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the program asks for each.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0x46;
    g.songEntry = 2;
    // (the board has more than the game plays: "Music" on the Game page can have them)
    g.songs = {
        {0x20, "levels_1", "Levels 1 to 19"},
        {0x34, "levels_20", "Levels 20 to 39"},
        {0x2F, "levels_40", "Levels 40 to 59"},
        {0x25, "levels_60", "Levels 60 to 79"},
        {0x2A, "levels_80", "From level 80 on"},
        {0x2C, "nearly_full", "The space is nearly full"},
        {0x3B, "mode", "The choice of a mode"},
        {0x3C, "game_over", "The end of a game"},
        {0x3E, "bonus", "The space tidied"},
        {0x29, "ranking", "The rankings"},
        {0x43, "how_to_play", "How to play"},
        {0x3A, "name", "A name for the ranking"},
        {0x21, "unused_21", "Only in the test menu: 21"},
        {0x22, "unused_22", "Only in the test menu: 22"},
        {0x23, "unused_23", "Only in the test menu: 23"},
        {0x26, "unused_26", "Only in the test menu: 26"},
        {0x27, "unused_27", "Only in the test menu: 27"},
        {0x28, "unused_28", "Only in the test menu: 28"},
        {0x2B, "unused_2b", "Only in the test menu: 2B"},
        {0x2D, "unused_2d", "Only in the test menu: 2D"},
        {0x2E, "unused_2e", "Only in the test menu: 2E"},
        {0x30, "unused_30", "Only in the test menu: 30"},
        {0x31, "unused_31", "Only in the test menu: 31"},
        {0x32, "unused_32", "Only in the test menu: 32"},
        {0x33, "unused_33", "Only in the test menu: 33"},
        {0x35, "unused_35", "Only in the test menu: 35"},
        {0x36, "unused_36", "Only in the test menu: 36"},
        {0x37, "unused_37", "Only in the test menu: 37"},
        {0x38, "unused_38", "Only in the test menu: 38"},
        {0x39, "unused_39", "Only in the test menu: 39"},
        {0x3D, "unused_3d", "Only in the test menu: 3D"},
        {0x3F, "unused_3f", "Only in the test menu: 3F"},
        {0x44, "unused_44", "Only in the test menu: 44"},
        {0x45, "unused_45", "Only in the test menu: 45"},
    };
}

} // namespace cps2recomp
