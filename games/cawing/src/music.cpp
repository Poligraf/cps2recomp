// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Carrier Air Wing: the custom soundtrack's songs (docs/SOUNDTRACK.md). The music is the numbers below 20.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0x20;
    g.songEntry = 2;
    g.musicBelow = 0x20;
    g.songs = {
        {0x00, "credit", "Credit In"},
        {0x01, "planes", "Choice of Plane"},
        {0x02, "orders", "The Orders (and the Hangar)"},
        {0x03, "take_off", "Take-off"},
        {0x07, "mission_1", "Mission 1"},
        {0x08, "mission_2", "Mission 2"},
        {0x09, "mission_3", "Mission 3"},
        {0x0A, "mission_4", "Mission 4"},
        {0x0B, "mission_5", "Mission 5"},
        {0x0C, "mission_6", "Mission 6"},
        {0x0D, "mission_7", "Mission 7"},
        {0x0E, "mission_8", "Mission 8"},
        {0x0F, "mission_9", "Mission 9"},
        {0x10, "mission_10", "Mission 10"},
        {0x11, "boss_1", "Boss (Missions 1 and 8)"},
        {0x12, "boss_2", "Boss (Missions 2 and 7)"},
        {0x13, "boss_3", "Boss (Missions 3, 6 and 10)"},
        {0x14, "boss_4", "Boss (Mission 4)"},
        {0x1E, "boss_5", "Boss (Missions 5 and 9)"},
        {0x05, "mission_clear", "Mission Clear"},
        {0x1D, "last_boss_down", "The Last Boss Is Down"},
        {0x1B, "all_clear", "Mission Accomplished"},
        {0x06, "epilogue", "After the War"},
        {0x18, "ending", "Ending (and Staff)"},
    };
}

} // namespace cps2recomp
