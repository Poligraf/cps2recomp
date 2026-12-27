// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pang! 3: the board's settings (the Board page), as in the other games: each "As the board is set" unless chosen, and a choice
// is what the test menu would have set. The game plays by the variables its settings are copied into (020F2A), reading each where it
// uses it: a choice is put in them before every frame, and the board's own as it is given up.
// Free play is the board's own coin mode (game.cfg's board_free_play), put in at once when it is switched.
#include "beat.h"
#include "pang3.h"
#include "state.h"

#include <iterator>

namespace cps2recomp {

bool ChoicesLeftOut(); // modes.cpp

namespace {
    using namespace pang3;

    constexpr const char *kPage = "Board";
    int Bit(int bit) {
        return Ram8(kSetOthers) >> bit & 1;
    }
    struct Setting {
        const char *name;
        uint32_t variable;
        int first;    // the variable's value for the first choice after "As the board is set"
        int (*own)(); // the board's own value, from its settings
    };
    constexpr Setting kSettingsChosen[] = {
        {"board_difficulty", kLevel, 0, [] { return Ram8(kSetLevel) & 7; }},
        {"board_lives", kLivesSet, 1, [] { return (Ram8(kSetOthers) & 3) == 3 ? 4 : 3 - (Ram8(kSetOthers) & 3); }},
        {"board_continue", kContinue, 0, [] { return Bit(6); }},
        {"board_demo_sound", kDemoSound, 0, [] { return Bit(5); }},
    };
    bool g_put[std::size(kSettingsChosen)] = {}; // (a choice is in the variable, not the board's own)

    // The value a variable is to have now (-1: the board's own, left alone)
    int Wanted(const Setting &setting) {
        // (attract mode with its sound, score attack with no continue)
        if (setting.variable == kDemoSound && beat::AttractMode()) {
            return 1;
        }
        if (setting.variable == kContinue && beat::ScoreAttack()) {
            return 0;
        }
        const int choice = ChoicesLeftOut() ? 0 : FeatureValue(setting.name);
        return choice <= 0 ? -1 : setting.first + choice - 1;
    }

    void FreePlay() {
        // (a mode of the menu's has none)
        const int wanted = ChoicesLeftOut() ? 0 : FeatureOn("free_play") ? 1 : Bit(2);
        if (Ram8(kFreePlay) != wanted) {
            SetRam8(kFreePlay, static_cast<uint8_t>(wanted));
        }
    }
} // namespace

void BoardFrame(Machine &machine) {
    if (machine.frame <= kBootFrames) {
        return; // (the board is checking its RAM, or has yet to read its settings)
    }
    if (machine.testSwitch) {
        return; // (the test menu reads the settings themselves)
    }
    for (size_t n = 0; n < std::size(kSettingsChosen); n++) {
        const Setting &setting = kSettingsChosen[n];
        const int value = Wanted(setting);
        if (value >= 0 || g_put[n]) {
            SetRam8(setting.variable, static_cast<uint8_t>(value >= 0 ? value : setting.own()));
        }
        g_put[n] = value >= 0;
    }
    FreePlay();
}

void BoardState(Archive &ar) {
    ar.Pod(g_put);
}

void RegisterBoard() {
    Game &game = TheGame();
    constexpr const char *kAsSet = "As the board is set";
    game.pages.push_back({kPage, "", "The board's own settings, as its test menu has them (Configuration): each as the board is set unless "
                                     "chosen here."});
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).",
                             kFeatureEnhanced});
    game.features.push_back({"board_difficulty", kPage, "Difficulty", "How hard the game is, 1 to 8. A new board: 4.", 0,
                             {kAsSet, "1, easiest", "2", "3", "4", "5", "6", "7", "8, hardest"}});
    game.features.push_back({"board_lives", kPage, "Lives", "The lives a player begins with. A new board: 3.",
                             0, {kAsSet, "1", "2", "3", "4"}});
    game.features.push_back({"board_continue", kPage, "Continue", "Whether a game over can be continued. A new board: on.", 0,
                             {kAsSet, "Off", "On"}});
    game.features.push_back({"board_demo_sound", kPage, "Demo sound", "Whether the attract mode plays sound. A new board: off.", 0,
                             {kAsSet, "Off", "On"}});
}

} // namespace cps2recomp
