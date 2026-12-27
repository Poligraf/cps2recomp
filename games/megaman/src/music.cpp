// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Man: The Power Battle: the custom soundtrack's songs (docs/SOUNDTRACK.md): the sound program's table (its header is
// where the word at 0FFE says, 1C80), and what each piece is, by who asks for it: the fights' from the table at 01D446, by
// course and boss, the rest one routine a song (01D476 to 01D51E).
#include "game.h"
#include "places.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = megaman::family::kSongTable;
    g.songCount = megaman::family::kSongCount;
    g.songEntry = megaman::family::kSongEntry;
    g.songs = {
        {0x01, "opening", "Opening"},
        {0x02, "player_select", "Player Select"},
        {0x03, "boss_select_1", "Boss Select (Course 1)"},
        {0x04, "boss_select_2", "Boss Select (Course 2)"},
        {0x05, "boss_select_3", "Boss Select (Course 3)"},
        {0x06, "versus", "Versus"},
        {0x0F, "guts_man", "Guts Man (and Dust Man)"},
        {0x0D, "wood_man", "Wood Man (and Plant Man)"},
        {0x11, "heat_man", "Heat Man (and Gyro Man)"},
        {0x0E, "cut_man", "Cut Man (and Magnet Man)"},
        {0x16, "ice_man", "Ice Man"},
        {0x0C, "crash_man", "Crash Man (and Napalm Man)"},
        {0x10, "gemini_man", "Gemini Man (and Freeze Man)"},
        {0x12, "turbo_man", "Turbo Man"},
        {0x13, "slash_man", "Slash Man"},
        {0x17, "cloud_man", "Cloud Man"},
        {0x14, "shade_man", "Shade Man"},
        {0x15, "junk_man", "Junk Man"},
        {0x09, "wily_castle", "Wily's Castle"},
        {0x18, "yellow_devil", "Yellow Devil and VAN Pookin"},
        {0x1F, "van_pookin", "VAN Pookin (one time in sixteen)"},
        {0x19, "dr_wily", "Dr. Wily"},
        {0x07, "boss_beaten", "Boss Beaten"},
        {0x1A, "dr_wily_beaten", "Dr. Wily Beaten"},
        {0x1B, "ending_mega_man", "Mega Man's Ending"},
        {0x1C, "ending_proto_man", "Proto Man's Ending"},
        {0x1D, "ending_bass", "Bass's Ending"},
        {0x1E, "staff", "Staff"},
        {0x08, "new_weapon", "New Weapon (and the Ranking)"},
        {0x0A, "continue", "Continue"},
        {0x0B, "game_over", "Game Over"},
    };
}

} // namespace cps2recomp
