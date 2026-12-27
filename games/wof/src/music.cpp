// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h). The sound program is
// Capcom's QSound driver, as Cadillacs and Dinosaurs' is: a table of its songs at 0x8006, four bytes a song, after a
// word of how many there are (0x15A); a song whose data starts with a 0 is music.
#include "wof.h"

namespace cps2recomp {

void RegisterMusic() {
    TheGame().songTable = 0x8006;
    TheGame().songCount = 0x15A;
    // Found by playing (CPS2RECOMP_SOUNDTRACK_LOG): attract mode with its sound, and a game begun at each of the
    // stage byte's parts (game.cpp's start_stage), from its start to its play. Those not heard yet are not listed.
    TheGame().songs = {
        {0x7B, "story", "Attract mode: the story"},
        {0x60, "opening", "A game's opening: Kuan-Ti's council"},
        {0x70, "select", "Choosing the warriors"},
        {0x61, "round_1", "Round 1"},
        {0x63, "round_2", "Round 2"},
        {0x74, "feast", "The feast after round 2"},
        {0x73, "eating_contest", "Bonus: the eating contest"},
        {0x64, "round_3", "Round 3"},
        {0x77, "ambush", "Round 3's second half: the ambush's words"},
        {0x6D, "round_3_second_half", "Round 3's second half"},
        {0x78, "victory", "The scene before round 4"},
        {0x65, "round_4", "Round 4"},
        {0x66, "round_5", "Round 5"},
        {0x79, "massacre", "Round 5's second half: the villagers' words"},
        {0x67, "round_5_second_half", "Round 5's second half"},
        {0x68, "round_6", "Round 6"},
        {0x85, "training", "Bonus: the training dummies"},
        {0x69, "round_7", "Round 7"},
        {0x6A, "round_8", "Round 8"},
        {0x6C, "round_9", "Round 9"},
        {0x6F, "last_fight", "The last fight: Akkila-Orkhan"},
    };
}

} // namespace cps2recomp
