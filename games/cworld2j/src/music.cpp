// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom World 2: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0x60;
    g.songEntry = 2;
    g.songs = {
        {0x02, "story", "The story"},
        {0x17, "name", "A name for the ranking"},
        {0x12, "hero", "The choice of a hero"},
        {0x11, "course", "The choice of a course"},
        {0x00, "beginner_1", "Beginner course: stage 1"},
        {0x01, "beginner_2", "Beginner course: stage 2"},
        {0x03, "normal_1", "Normal course: stages 1 and 2"},
        {0x04, "normal_3", "Normal course: stage 3"},
        {0x05, "normal_4", "Normal course: stages 4 and 5"},
        {0x07, "expert_1", "Expert course: stage 1"},
        {0x08, "expert_2", "Expert course: stage 2"},
        {0x09, "expert_3", "Expert course: stage 3"},
        {0x0A, "expert_4", "Expert course: stages 4 to 7"},
        {0x0B, "expert_8", "Expert course: stage 8"},
        {0x0C, "expert_9", "Expert course: stage 9"},
        {0x46, "questions_beginner_1", "Beginner course: the first questions"},
        {0x47, "questions_beginner_2", "Beginner course: from the fifth question"},
        {0x48, "questions_beginner_3", "Beginner course: from the eighth question"},
        {0x49, "questions_normal_1", "Normal course: the first questions"},
        {0x4A, "questions_normal_2", "Normal course: from the fifth question"},
        {0x4B, "questions_normal_3", "Normal course: from the eighth question"},
        {0x4C, "questions_expert_1", "Expert course: the first questions"},
        {0x4D, "questions_expert_2", "Expert course: from the fifth question"},
        {0x4E, "questions_expert_3", "Expert course: from the eighth question"},
        {0x4F, "questions_boss_1", "A boss: the first questions"},
        {0x50, "questions_boss_2", "A boss: from the fifth question"},
        {0x51, "questions_boss_3", "A boss: from the eighth question"},
        {0x52, "questions_strong_1", "A strong opponent: the first questions"},
        {0x53, "questions_strong_2", "A strong opponent: from the fifth question"},
        {0x54, "questions_strong_3", "A strong opponent: from the eighth question"},
        {0x56, "last_vitality", "The last vitality"},
        {0x1B, "final", "The last battle"},
        {0x0D, "opponent", "An opponent"},
        {0x10, "meeting", "Somebody on the way"},
        {0x0F, "won", "A fight won"},
        {0x18, "points", "The points"},
        {0x1A, "last_gate", "Before the last battle"},
        {0x0E, "stage_over", "A stage crossed"},
        {0x19, "ending", "The ending"},
        {0x16, "game_over", "The end of a game"},
    };
}

} // namespace cps2recomp
