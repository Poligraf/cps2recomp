// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons: the board's music numbers (from sound_program's song table at 0x1106, 0x7F entries of 2 bytes:
// the music is the first 0x20, the sound effects the rest) and what the player sees for each in the custom soundtrack
// window. The sixteen stages share seven tunes, each heard at its stages' start (the game task's step 4); the rest were
// heard where they play, or are named by their number. 1A, 1B and 1E are short calls the game makes all through play
// (a treasure, the hand that points on): left to the board.
#include "game.h"

namespace cps2recomp {

void RegisterMusic(Game &g) {
    g.songTable = 0x1106;
    g.songCount = 0x7F;
    g.songEntry = 2;
    g.songs = {
        {0x17, "title_opening", "Title (Opening)", true},
        {0x18, "title", "Title"},
        {0x1D, "story", "Story"},
        {0x1F, "characters", "The Characters"},
        {0x0C, "player_select", "Player Select"},
        {0x1C, "stage_start", "Stage Start", true},
        {0x0B, "stage_1", "Stages 1 and 16"},
        {0x02, "stage_2", "Stages 2 and 9"},
        {0x03, "stage_3", "Stages 3, 6 and 13"},
        {0x04, "stage_4", "Stages 4 and 14"},
        {0x09, "stage_5", "Stages 5 and 11"},
        {0x00, "stage_7", "Stages 7, 10 and 15"},
        {0x01, "stage_8", "Stages 8 and 12"},
        {0x06, "boss", "Boss"},
        {0x15, "boss_beaten", "Boss Beaten", true},
        {0x13, "stage_clear", "Stage Clear", true},
        {0x0D, "theme_0d", "Theme 0D"},
        {0x05, "theme_05", "Theme 05"},
        {0x07, "theme_07", "Theme 07"},
        {0x08, "theme_08", "Theme 08"},
        {0x0A, "theme_0a", "Theme 0A"},
        {0x0E, "theme_0e", "Theme 0E"},
        {0x0F, "theme_0f", "Theme 0F"},
        {0x10, "theme_10", "Theme 10"},
        {0x11, "theme_11", "Theme 11"},
        {0x12, "theme_12", "Theme 12"},
        {0x14, "theme_14", "Theme 14"},
        {0x16, "theme_16", "Theme 16"},
        {0x19, "theme_19", "Theme 19"},
    };
}

} // namespace cps2recomp
