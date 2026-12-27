// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pang! 3: the custom soundtrack's songs (docs/SOUNDTRACK.md): the sound program's table, and what each piece is, by who asks for it:
// the stages' from the table at 0231F2, the rest one routine a song (02318A to 0231C0, 02326A).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1C82;
    g.songCount = 0xD4;
    g.songEntry = 2;
    g.songs = {
        {0x11, "stage_a", "The Stages: Rousseau, Monet, Renoir, Ingres"},
        {0x13, "stage_b", "The Stages: Munch, the Orient, Modigliani, Mona Lisa"},
        {0x12, "stage_c", "The Stages: Hokusai, Tutankhamen, Michelangelo, La Venus du Milo"},
        {0x14, "stage_d", "The Stages: Van Gogh, Millet, Lautrec, La Nascita di Venere, Sharaku"},
        {0x08, "last_stage", "The Last Stage"},
        {0x03, "panic", "Panic"},
        {0x04, "panic_crowded", "Panic, Ten Balloons or More"},
        {0x05, "panic_last", "Panic, Its Last Level"},
        {0x10, "hints", "The Beginner's Hints"},
        {0x0D, "stage_clear", "Stage Clear"},
        {0x09, "continue", "Continue?"},
        {0x0A, "name", "A Name for the Ranking"},
        {0x15, "ending", "Ending"},
        {0x0C, "staff", "Staff"},
    };
}

} // namespace cps2recomp
