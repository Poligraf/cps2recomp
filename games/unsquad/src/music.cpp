// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// U.N. Squadron: the custom soundtrack's songs (docs/SOUNDTRACK.md). The sound program has two tables, one in each of its banks
// (at 0E57 and 8000), and the music is the numbers below 20.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x0E5A;
    g.songCount = 0x20;
    g.songEntry = 2;
    g.musicBelow = 0x20;
    g.songs = {
        {0x00, "credit", "Credit In"},
        {0x01, "pilots", "Choice of Pilot"},
        {0x02, "shop", "The Shop"},
        {0x03, "game_over", "Game Over"},
        {0x04, "mission_1", "Mission 1"},
        {0x05, "mission_2", "Mission 2"},
        {0x06, "mission_3", "Mission 3"},
        {0x09, "mission_4", "Mission 4"},
        {0x08, "mission_5", "Mission 5"},
        {0x18, "mission_6", "Mission 6"},
        {0x0A, "mission_7", "Mission 7"},
        {0x0B, "mission_8", "Mission 8"},
        {0x0C, "mission_9", "Mission 9"},
        {0x0D, "mission_10", "Mission 10"},
        {0x17, "mission_special", "Special Mission"},
        {0x0E, "boss_1", "Boss (Missions 2 and 5)"},
        {0x0F, "boss_2", "Boss (Missions 1 and 6)"},
        {0x10, "boss_3", "Boss (Mission 8)"},
        {0x11, "boss_4", "Boss (Missions 4 and 7)"},
        {0x12, "boss_5", "Boss (Missions 3 and 9)"},
        {0x13, "mission_clear", "Mission Clear"},
        {0x15, "last_mission_clear", "Last Mission Clear"},
        {0x16, "ending", "Ending (and Staff)"},
        {0x14, "after_staff", "After the Staff"},
        {0x19, "special_orders", "Special Mission: the Orders"},
    };
}

} // namespace cps2recomp
