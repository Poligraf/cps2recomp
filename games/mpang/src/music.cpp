// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mighty! Pang: the custom soundtrack's songs (docs/SOUNDTRACK.md), by where the game plays them.
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x9002;
    g.songCount = 0x98;
    g.songs = {
        {0x00, "title", "The Title"},
        {0x0E, "mode_select", "Mode Select"},
        {0x1E, "world_map", "The World Map (and How to Play)"},
        {0x16, "himeji_castle", "Himeji Castle (and Himalaya, Mont-St-Michel and Quebec)"},
        {0x0F, "great_wall", "The Great Wall"},
        {0x17, "ayers_rock", "Ayers Rock (and Arctic Circle and Big Ben)"},
        {0x10, "angkor_wat", "Angkor Wat"},
        {0x11, "kremlin", "Kremlin"},
        {0x12, "kilimanjaro", "Kilimanjaro (and Sahara)"},
        {0x13, "abu_simbel", "Abu Simbel"},
        {0x14, "santorini", "Santorini (and Colosseo)"},
        {0x15, "neuschwanstein", "Neuschwanstein (and Amsterdam)"},
        {0x1A, "amazon", "The Amazon (and Angel Fall and Mayan Ruin)"},
        {0x18, "monument_valley", "Monument Valley"},
        {0x19, "statue_of_liberty", "The Statue of Liberty"},
        {0x1B, "bonus_stage", "Bonus Stage"},
        {0x07, "hurry_up", "Hurry Up"},
        {0x02, "last_seconds", "The Last Seconds"},
        {0x09, "stage_clear", "Stage Clear", true},
        {0x0A, "tour_clear", "The Tour Is Over"},
        {0x0B, "ending", "Ending (Tour and Expert)"},
        {0x0C, "ending_panic", "Ending (Panic)"},
        {0x05, "continue", "Continue"},
        {0x03, "name_entry", "Enter Your Name"},
        {0x04, "game_over", "Game Over", true},
        {0x0D, "ranking", "The Rankings"},
    };
}

} // namespace cps2recomp
