// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Mega Man 2: The Power Fighters: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h). The sound
// program (Capcom's driver 1.15) keeps a table of its songs at 0x9006, four bytes a song, after a word of how many there are
// at 0x9000, as Capcom's other games do.
#include "megaman2.h"

namespace cps2recomp {

void RegisterMusic() {
    TheGame().songTable = 0x9006;
    TheGame().songCount = 0x3BF;
    // Found by playing (CPS2RECOMP_SOUNDTRACK_LOG): the ladder movie through the three stories, the last boss as each of the
    // four characters to his ending, and the continue; the bosses' from the table at 01E230 (by story and boss), beside what
    // the program asks for (01D0D0's callers).
    TheGame().songs = {
        {0x2A, "notice", "The show's start, with QSound's notice", true},
        {0x01, "story", "The story and the title"},
        {0x02, "high_scores", "The high scores"},
        {0x03, "player_select", "The choice of character, and of the story"},
        {0x04, "boss_select", "The choice of boss"},
        {0x05, "versus", "The versus picture", true},
        {0x1A, "shadow_man", "Shadow Man"},
        {0x0E, "plant_man", "Plant Man"},
        {0x11, "gyro_man", "Gyro Man"},
        {0x1D, "centaur_man", "Centaur Man"},
        {0x16, "bubble_man", "Bubble Man"},
        {0x19, "heat_man", "Heat Man"},
        {0x20, "mad_grinder", "Mad Grinder"},
        {0x14, "cut_man", "Cut Man"},
        {0x1E, "stone_man", "Stone Man"},
        {0x13, "shade_man", "Shade Man"},
        {0x15, "elec_man", "Elec Man"},
        {0x2F, "elec_man_2", "Elec Man, now and then in place of his own"},
        {0x1B, "dive_man", "Dive Man"},
        {0x12, "slash_man", "Slash Man"},
        {0x1F, "yellow_devil", "Yellow Devil"},
        {0x0F, "guts_man", "Guts Man"},
        {0x1C, "pharaoh_man", "Pharaoh Man"},
        {0x17, "air_man", "Air Man"},
        {0x18, "quick_man", "Quick Man"},
        {0x10, "gemini_man", "Gemini Man"},
        {0x0D, "napalm_man", "Napalm Man"},
        {0x21, "mech_dragon", "Mech Dragon"},
        {0x0A, "castle", "On the way to Wily's castle"},
        {0x22, "wily_machine", "Wily Machine"},
        {0x23, "wily_capsule", "Dr. Wily in his capsule"},
        {0x06, "boss_beaten", "A boss beaten", true},
        {0x09, "visit", "Somebody comes after a fight"},
        {0x08, "visit_2", "Somebody comes after a fight (another tune)"},
        {0x07, "new_weapon", "A new weapon", true},
        {0x0B, "continue", "The continue"},
        {0x0C, "game_over", "The game over, and a name entered"},
        {0x28, "castle_falls", "Wily's castle falls", true},
        {0x24, "ending_mega_man", "Mega Man's ending"},
        {0x25, "ending_proto_man", "Proto Man's ending, and his staff"},
        {0x26, "ending_bass", "Bass's ending"},
        {0x27, "ending_duo", "Duo's ending"},
        {0x29, "staff_mega_man", "The staff, for Mega Man"},
        {0x2D, "staff_bass", "The staff, for Bass"},
        {0x2E, "staff_duo", "The staff, for Duo"},
    };
}

} // namespace cps2recomp
