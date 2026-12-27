// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz & Dragons: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0x50;
    g.songEntry = 2;
    g.songs = {
        {0x49, "story", "The Story"},
        {0x48, "title", "Title"},
        {0x4A, "heroes", "Four Brave Adventurers"},
        {0x20, "select", "Select Your Character"},
        {0x21, "map", "The Map"},
        {0x22, "woods_of_legend", "Stage 1: Woods of Legend"},
        {0x23, "the_flatfield", "Stage 2: The Flatfield"},
        {0x24, "beast_mountain", "Stage 2: Beast Mountain"},
        {0x25, "chateau_of_avalon", "Stage 3: Chateau of Avalon"},
        {0x26, "fairy_lake", "Stage 4: Fairy Lake"},
        {0x27, "midnight_forest", "Stage 5: Midnight Forest"},
        {0x28, "destroyed_town", "Stage 5: Destroyed Town"},
        {0x29, "dungeon", "Stage 6: Dungeon"},
        {0x2A, "gordians_palace", "Stage 7: Gordian's Palace"},
        {0x3D, "prepare", "Prepare For an Opponent"},
        {0x3E, "prepare_boss", "Prepare For a Stage's Last Opponent"},
        {0x3F, "prepare_gordian", "Prepare For Gordian"},
        {0x40, "prepare_elf", "Prepare For the Elf (and the Inn)"},
        {0x2B, "battle_1", "Weak Opponent"},
        {0x2C, "battle_1_from_6", "Weak Opponent (from the Sixth Question)"},
        {0x2D, "battle_1_from_11", "Weak Opponent (from the Eleventh)"},
        {0x2E, "battle_2", "Opponent"},
        {0x2F, "battle_2_from_6", "Opponent (from the Sixth Question)"},
        {0x30, "battle_2_from_11", "Opponent (from the Eleventh)"},
        {0x31, "battle_3", "Strong Opponent"},
        {0x32, "battle_3_from_6", "Strong Opponent (from the Sixth Question)"},
        {0x33, "battle_3_from_11", "Strong Opponent (from the Eleventh)"},
        {0x34, "boss", "A Stage's Last Opponent"},
        {0x35, "boss_from_6", "A Stage's Last Opponent (from the Sixth Question)"},
        {0x36, "boss_from_11", "A Stage's Last Opponent (from the Eleventh)"},
        {0x37, "gordian", "Gordian"},
        {0x38, "gordian_from_6", "Gordian (from the Sixth Question)"},
        {0x39, "gordian_from_11", "Gordian (from the Eleventh)"},
        {0x3A, "last_vitality", "The Last of the Vitality"},
        {0x3B, "elf", "The Elf (and the Inn)"},
        {0x45, "category", "Category Select Chance"},
        {0x4B, "point_clear", "Point Clear"},
        {0x3C, "stage_clear", "Stage Clear (and Treasure)"},
        {0x44, "continue", "Continue?"},
        {0x47, "game_over", "Game Over"},
        {0x41, "ending", "Ending"},
        {0x42, "name_entry", "Name Entry"},
        {0x43, "ranking", "Ranking"},
    };
}

} // namespace cps2recomp
