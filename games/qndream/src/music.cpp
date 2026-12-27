// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz Nanairo Dreams: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x9006;
    g.songCount = 0x300;
    g.songs = {
        {0x2E, "capcom", "The first notices"},
        {0x24, "story_1", "The show: the story, its beginning"},
        {0x25, "story_2", "The show: the story, its end"},
        {0x2A, "ranking", "The ranking"},
        {0x0A, "fairy", "The fairy"},
        {0x0C, "name", "A new player's name"},
        {0x0D, "board_spring", "The board, April to June"},
        {0x20, "board_summer", "The board, July to September"},
        {0x01, "megumi", "Megumi Morinaga"},
        {0x02, "kumiko", "Kumiko Ezaki"},
        {0x03, "emi", "Emi Sakuma"},
        {0x04, "saki", "Saki Kanebo"},
        {0x05, "mayumi", "Mayumi Tohato"},
        {0x06, "momoko", "Momoko Fujiya"},
        {0x07, "charlotte", "Charlotte"},
        {0x08, "comic", "Somebody else in town"},
        {0x0B, "demon", "The demon"},
        {0x12, "hearts", "Whose heart do you want to know?"},
        {0x11, "month", "A new month"},
        {0x13, "scene_13", "Scenes with Kumiko"},
        {0x19, "scene_19", "A scene with Kumiko"},
        {0x16, "scene_16", "A scene with Momoko"},
        {0x1C, "scene_1c", "Scenes with Momoko and Megumi"},
        {0x14, "scene_14", "Scenes with Charlotte: 14"},
        {0x1E, "scene_1e", "Scenes with Charlotte: 1E"},
        {0x1F, "scene_1f", "Scenes with Charlotte: 1F"},
        {0x18, "scene_18", "Scenes with Saki"},
        {0x15, "scene_15", "Scenes with Mayumi and Megumi"},
        {0x1D, "scene_1d", "A scene with Mayumi"},
        {0x17, "scene_17", "Scenes with Kumiko and Momoko"},
        {0x1A, "scene_1a", "Scenes with several of them"},
        {0x1B, "danger", "Danger"},
        {0x23, "heroine", "The masked heroine"},
        {0x21, "demon_king_1", "The demon king"},
        {0x22, "demon_king_2", "The demon king's true shape"},
        {0x2D, "staff", "The staff, after a happy ending"},
        {0x2B, "ending_megumi", "Megumi's ending"},
        {0x2C, "ending", "The others' endings, and the staff"},
        {0x0F, "continue", "Continue?"},
        {0x10, "game_over", "The end of a game"},
    };
}

} // namespace cps2recomp
