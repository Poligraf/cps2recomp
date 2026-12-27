// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magic Sword: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the game plays them: each floor's own, the
// bosses', and what the game's parts ask for (a routine each from 001C78).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1004;
    g.songCount = 0x57;
    g.songEntry = 2;
    g.songs = {
        {0x00, "ending", "The Wizard's Words (and the Ending)"},
        {0x02, "way_to_the_tower", "The Way to the Tower"},
        {0x03, "floor_1", "Floor 1"},
        {0x0F, "floor_2", "Floor 2 (and most of the others)"},
        {0x0D, "floor_3", "Floor 3 (and 7, 19, 22, 39, 42, 46 and 48)"},
        {0x04, "floor_6", "Floor 6 (and 9 and 20)"},
        {0x0E, "floor_11", "Floor 11 (and 28, 31 and 33)"},
        {0x05, "floor_14", "Floor 14 (and 17)"},
        {0x06, "floor_26", "Floor 26 (and 30, 32 and 34)"},
        {0x07, "floor_38", "Floor 38 (and 41, 43 and 45)"},
        {0x10, "floor_50", "Floor 50"},
        {0x16, "boss_appears", "A Boss Appears"},
        {0x09, "boss_chimera", "Boss: the Chimera (the Tower's Gate, Floors 12 and 49)"},
        {0x08, "boss_dragon", "Boss: the Dragon (Floors 4 and 17)"},
        {0x0A, "boss_floor_24", "Boss: Floor 24"},
        {0x0B, "boss_floor_36", "Boss: Floor 36"},
        {0x0C, "boss_drokmar", "Boss: Drokmar"},
        {0x17, "boss_beaten", "Boss Beaten", true},
        {0x11, "into_the_tower", "Into the Tower (and Evil Vanquished)"},
        {0x1B, "orb_broken", "The Black Orb Broken"},
        {0x12, "staff", "Staff"},
        {0x14, "game_over", "Game Over", true},
        {0x13, "ranking", "Enter Your Name"},
    };
}

} // namespace cps2recomp
