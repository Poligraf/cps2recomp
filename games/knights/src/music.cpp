// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round: the custom soundtrack's songs (docs/SOUNDTRACK.md): the sound program's table (at 1106, as The
// King of Dragons') and what each piece is, by the stage the game asks for it on (the table at 007812) and the log of what
// it asks for (CPS2RECOMP_SOUNDTRACK_LOG).
#include "game.h"

namespace cps2recomp {

void RegisterMusic(Game &g) {
    g.songTable = 0x1106;
    g.songCount = 0x75;
    g.songEntry = 2;
    g.songs = {
        {0x00, "credit", "Credit In"},
        {0x1A, "player_select", "Player Select"},
        {0x1B, "stage_map", "Stage Map"},
        {0x01, "stage_1", "Stage 1"},
        {0x0D, "boss_1", "Stage 1's Boss"},
        {0x02, "stage_2", "Stage 2"},
        {0x0E, "boss_2", "Stage 2, Part 2 (Boss)"},
        {0x03, "stage_3", "Stage 3 (and Stage 7, Parts 1, 3 and 5)"},
        {0x04, "stage_4", "Stage 4"},
        {0x05, "stage_4_part_2", "Stage 4, Part 2"},
        {0x06, "stage_5", "Stage 5"},
        {0x10, "boss_5", "Stage 5's Boss"},
        {0x07, "stage_6", "Stage 6"},
        {0x08, "stage_6_part_2", "Stage 6, Part 2"},
        {0x11, "boss_6", "Stage 6's Boss"},
        {0x16, "stage_7_part_2", "Stage 7, Parts 2 and 4 (and the staff)"},
        {0x13, "boss_7", "Stage 7, Part 5's Boss"},
        {0x09, "stage_7_part_6", "Stage 7, Part 6"},
        {0x12, "last_boss", "The Last Boss"},
        {0x14, "last_boss_beaten", "The Last Boss Beaten"},
        {0x1D, "part_clear", "Part Clear"},
        {0x1E, "boss_beaten", "Boss Beaten"},
        {0x0B, "stage_clear", "Stage Clear"},
        {0x0A, "ending", "Ending"},
        {0x18, "ending_2", "Ending 2"},
        {0x19, "name_entry", "Name Entry"},
        {0x1C, "ranking", "Ranking"},
        {0x0C, "theme_0c", "Theme 0C"},
        {0x0F, "theme_0f", "Theme 0F"},
        {0x15, "theme_15", "Theme 15"},
        {0x17, "theme_17", "Theme 17"},
    };
}

} // namespace cps2recomp
