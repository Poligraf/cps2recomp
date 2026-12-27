// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Three Wonders: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the movies hear them asked for.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0xE8;
    g.songEntry = 2;
    g.songs = {
        {0x2F, "title", "Three Wonders"},
        {0xE6, "select", "The Choice of a Game"},
        {0x20, "wanderers_1", "Midnight Wanderers: Stage 1"},
        {0x22, "wanderers_1_golem", "Midnight Wanderers: Golem Wood (Stage 1)"},
        {0x23, "wanderers_1_caves", "Midnight Wanderers: The Caves (Stage 1)"},
        {0x25, "wanderers_2", "Midnight Wanderers: Stage 2"},
        {0x26, "wanderers_2_boss", "Midnight Wanderers: Stage 2's Boss"},
        {0x27, "wanderers_3", "Midnight Wanderers: Stage 3"},
        {0x28, "wanderers_3_dumpty", "Midnight Wanderers: Dumpty (Stage 3)"},
        {0x29, "wanderers_boss", "Midnight Wanderers: A Boss (Stages 3 and 5)"},
        {0x2A, "wanderers_4", "Midnight Wanderers: Stage 4"},
        {0x2C, "wanderers_5", "Midnight Wanderers: Stage 5"},
        {0x2D, "wanderers_5_boss", "Midnight Wanderers: The Last Boss"},
        {0x30, "wanderers_clear", "Midnight Wanderers: Stage Clear", true},
        {0x32, "wanderers_ending", "Midnight Wanderers: Ending"},
        {0x2E, "wanderers_name", "Midnight Wanderers: A Name for the Ranking"},
        {0x35, "chariot_1", "Chariot: Stage 1"},
        {0x36, "chariot_2", "Chariot: Stage 2"},
        {0x37, "chariot_3", "Chariot: Stage 3"},
        {0x38, "chariot_4", "Chariot: Stage 4"},
        {0x39, "chariot_5", "Chariot: Stage 5"},
        {0xE4, "chariot_6", "Chariot: Stage 6"},
        {0xE5, "chariot_7", "Chariot: Stage 7"},
        {0x34, "chariot_midway", "Chariot: The Enemy Midway"},
        {0x3A, "chariot_1_boss", "Chariot: Stage 1's Boss"},
        {0x3B, "chariot_2_boss", "Chariot: Stage 2's Boss"},
        {0x3C, "chariot_3_boss", "Chariot: Stage 3's Boss"},
        {0x3D, "chariot_4_boss", "Chariot: Stage 4's Boss"},
        {0xC8, "chariot_5_boss", "Chariot: Stage 5's Boss"},
        {0x2B, "chariot_6_boss", "Chariot: Stage 6's Boss"},
        {0xC4, "chariot_7_boss", "Chariot: Stage 7's Boss"},
        {0xC2, "chariot_clear", "Chariot: Stage Clear", true},
        {0x33, "chariot_ending", "Chariot: Ending"},
        {0xC7, "chariot_name", "Chariot: A Name for the Ranking"},
        {0x40, "dont_pull_1", "Don't Pull: Rounds 1, 5, 9 and so on"},
        {0x41, "dont_pull_2", "Don't Pull: Rounds 2, 6, 10 and so on"},
        {0x42, "dont_pull_3", "Don't Pull: Rounds 3, 7, 11 and so on"},
        {0x43, "dont_pull_4", "Don't Pull: Rounds 4, 8, 12 and so on"},
        {0x7B, "dont_pull_start", "Don't Pull: A Round Begins", true},
        {0x5D, "dont_pull_time", "Don't Pull: Time Over", true},
        {0x3E, "dont_pull_ending", "Don't Pull: Ending"},
    };
}

} // namespace cps2recomp
