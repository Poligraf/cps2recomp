// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs: the board's music numbers (from sound_program's song table at 0x1002, 0x5A entries of 2 bytes: the music is
// the first 0x13, the sound effects from 0x22) and what the player sees for each in the custom soundtrack window. The
// missions' songs were found from the sound commands as each began (a run up the first four missions, and runs begun
// at the later ones with Start at mission), the bosses', the clear and the game over where they play; the rest are
// named by their number (01 is heard as a game begins, 0C in the game over's ranking).
#include "game.h"

namespace cps2recomp {

void RegisterMusic(Game &g) {
    g.songTable = 0x1002;
    g.songCount = 0x5A;
    g.songEntry = 2;
    g.songs = {
        {0x02, "mission_1", "Mission 1"},
        {0x03, "mission_2", "Mission 2"},
        {0x04, "mission_3", "Mission 3"},
        {0x05, "mission_4", "Mission 4"},
        {0x06, "mission_5", "Mission 5"},
        {0x07, "mission_6", "Mission 6"},
        {0x0F, "mission_7", "Mission 7 (and Mission 3's last part)"},
        {0x08, "boss", "Boss"},
        {0x09, "boss_2", "Boss 2"},
        {0x0E, "mission_clear", "Mission Clear", true},
        {0x0D, "game_over", "Game Over", true},
        {0x0A, "best_fighters", "Best Fighters"},
        {0x00, "theme_00", "Theme 00"},
        {0x01, "theme_01", "Theme 01"},
        {0x0B, "theme_0b", "Theme 0B"},
        {0x0C, "theme_0c", "Theme 0C"},
        {0x10, "theme_10", "Theme 10"},
        {0x11, "theme_11", "Theme 11"},
        {0x12, "theme_12", "Theme 12"},
    };
}

} // namespace cps2recomp
