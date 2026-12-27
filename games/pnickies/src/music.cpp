// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pnickies: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the program asks for each.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0x4C;
    g.songEntry = 2;
    // (the board has many more than the game plays: "Music" on the Game page can have them)
    g.songs = {
        {0x28, "one_player", "One player, or two side by side"},
        {0x25, "versus", "Against each other"},
        {0x42, "all_clear", "Level 100: all clear"},
        {0x43, "results", "The results"},
        {0x40, "bottle_full", "The bottle is full", true},
        {0x47, "game_over", "Game over", true},
        {0x4B, "versus_won", "A game won against the other", true},
        {0x20, "unused_20", "Only in the test menu: 20"},
        {0x21, "unused_21", "Only in the test menu: 21"},
        {0x22, "unused_22", "Only in the test menu: 22"},
        {0x23, "unused_23", "Only in the test menu: 23"},
        {0x24, "unused_24", "Only in the test menu: 24"},
        {0x26, "unused_26", "Only in the test menu: 26"},
        {0x27, "unused_27", "Only in the test menu: 27"},
        {0x29, "unused_29", "Only in the test menu: 29"},
        {0x2A, "unused_2a", "Only in the test menu: 2A"},
        {0x2B, "unused_2b", "Only in the test menu: 2B"},
        {0x2C, "unused_2c", "Only in the test menu: 2C"},
        {0x2D, "unused_2d", "Only in the test menu: 2D"},
        {0x2E, "unused_2e", "Only in the test menu: 2E"},
        {0x2F, "unused_2f", "Only in the test menu: 2F"},
        {0x30, "unused_30", "Only in the test menu: 30"},
        {0x31, "unused_31", "Only in the test menu: 31"},
        {0x32, "unused_32", "Only in the test menu: 32"},
        {0x33, "unused_33", "Only in the test menu: 33"},
        {0x34, "unused_34", "Only in the test menu: 34"},
        {0x35, "unused_35", "Only in the test menu: 35"},
        {0x36, "unused_36", "Only in the test menu: 36"},
        {0x37, "unused_37", "Only in the test menu: 37"},
        {0x38, "unused_38", "Only in the test menu: 38"},
        {0x39, "unused_39", "Only in the test menu: 39"},
        {0x3A, "unused_3a", "Only in the test menu: 3A"},
        {0x3B, "unused_3b", "Only in the test menu: 3B"},
        {0x3C, "unused_3c", "Only in the test menu: 3C"},
        {0x3D, "unused_3d", "Only in the test menu: 3D"},
        {0x3E, "unused_3e", "Only in the test menu: 3E", true},
        {0x3F, "unused_3f", "Only in the test menu: 3F", true},
        {0x41, "unused_41", "Only in the test menu: 41"},
        {0x44, "unused_44", "Only in the test menu: 44"},
        {0x45, "unused_45", "Only in the test menu: 45"},
        {0x46, "unused_46", "Only in the test menu: 46", true},
        {0x48, "unused_48", "Only in the test menu: 48", true},
        {0x49, "unused_49", "Only in the test menu: 49"},
        {0x4A, "unused_4a", "Only in the test menu: 4A", true},
    };
}

} // namespace cps2recomp
