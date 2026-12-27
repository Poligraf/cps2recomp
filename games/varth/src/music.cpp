// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Varth: the custom soundtrack's songs (docs/SOUNDTRACK.md). One table in the sound ROM, at 1106, and the music is the numbers below 20.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0x20;
    g.songEntry = 2;
    g.musicBelow = 0x20;
    g.songs = {
        {0x14, "pods", "Pod Select"},
        {0x00, "area_1", "Areas 1, 16 and 30"},
        {0x01, "area_2", "Area 2"},
        {0x02, "area_3", "Area 3"},
        {0x0B, "area_4", "Areas 4 and 21"},
        {0x07, "area_5", "Areas 5 and 10"},
        {0x08, "area_6", "Areas 6 and 26"},
        {0x0D, "area_7", "Areas 7 and 22"},
        {0x06, "area_8", "Area 8"},
        {0x05, "area_9", "Areas 9 and 13"},
        {0x0E, "area_11", "Areas 11 and 23"},
        {0x1F, "area_12", "Areas 12 and 17"},
        {0x09, "area_14", "Area 14"},
        {0x0F, "area_15", "Areas 15 and 24"},
        {0x03, "area_18", "Areas 18 and 28"},
        {0x10, "area_19", "Areas 19 and 25"},
        {0x1E, "area_20", "Area 20"},
        {0x04, "area_27", "Area 27"},
        {0x11, "area_29", "Area 29"},
        {0x0A, "spider", "Boss: Spider (Area 1)"},
        {0x0C, "satellite", "Boss: Satellite (Areas 4 and 21)"},
        {0x12, "area_clear", "Area Clear"},
        {0x13, "last_clear", "Final Stage Clear"},
        {0x17, "ending", "Ending"},
        {0x1A, "staff", "Staff"},
        {0x1B, "continue", "Continue"},
        {0x1C, "game_over", "Game Over"},
        {0x16, "ranking", "Ranking"},
        {0x15, "other_15", "Another (not heard in play yet)"},
    };
}

} // namespace cps2recomp
