// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Eco Fighters: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h). The sound program (Capcom's
// driver 1.04) keeps a table of its songs at 0x9006, four bytes a song, after a word of how many there are at 0x9000, as
// Capcom's other games do.
#include "ecofghtr.h"

namespace cps2recomp {

void RegisterMusic() {
    TheGame().songTable = 0x9006;
    TheGame().songCount = 0x151;
    // Found by playing (CPS2RECOMP_SOUNDTRACK_LOG): attract mode with its sound on, the ladder movie through the seven stages to
    // the ending and its staff, the continue and the game over, beside what the program asks for (005A90's
    // callers).
    TheGame().songs = {
        {0x11, "logo", "The Capcom logo", true},
        {0x10, "story", "The story"},
        {0x1B, "briefing", "Dr. Moly's words as a stage begins"},
        {0x1C, "goyolk", "Goyolk's words as stages 6 and 7 begin"},
        {0x00, "stage_1", "Stage 1"},
        {0x01, "stage_2", "Stage 2"},
        {0x02, "stage_3", "Stage 3"},
        {0x03, "stage_4", "Stage 4"},
        {0x04, "stage_5", "Stage 5"},
        {0x05, "stage_6", "Stage 6"},
        {0x06, "stage_7", "Stage 7"},
        {0x07, "boss_1", "Stage 1's boss"},
        {0x08, "boss_2", "Stage 2's boss"},
        {0x09, "boss_3", "Stage 3's boss"},
        {0x0A, "boss_4", "Stage 4's boss"},
        {0x0B, "boss_5", "Stage 5's boss"},
        {0x0C, "boss_6", "Stage 6's boss"},
        {0x0D, "boss_7", "Stage 7's boss"},
        {0x0E, "last_boss", "The last boss"},
        {0x0F, "last_boss_2", "The last boss's last form"},
        {0x17, "stage_clear", "A stage cleared", true},
        {0x13, "continue", "The continue, and a name entered"},
        {0x14, "game_over", "The game over", true},
        {0x15, "high_scores", "The high scores"},
        {0x19, "ending", "The ending"},
        {0x1A, "staff", "The staff"},
    };
}

} // namespace cps2recomp
