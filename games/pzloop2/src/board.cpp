// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puzz Loop 2: the board's settings (the Board page), as in the other games: each "As the board is set" unless chosen, and a choice
// is what the test menu would have set. The game plays by the variables its settings are copied into (00984C), reading each where it
// uses it: a choice is put in them before every frame, and the board's own once as the test menu opens, which shows and saves them.
// Free play is the board's own coin mode (game.cfg's board_free_play), put in at once when it is switched.
#include "beat.h"
#include "pzloop2.h"
#include "state.h"

#include <iterator>

namespace cps2recomp {

bool ChoicesLeftOut(); // modes.cpp

namespace {
    using namespace pzloop2;

    constexpr const char *kPage = "Board";
    struct Setting {
        const char *name;
        uint32_t variable;
        uint32_t record; // its byte in the settings
        int first;       // the variable's value for the first choice after "As the board is set"
    };
    constexpr Setting kSettingsChosen[] = {
        {"board_difficulty", kDifficulty, 0x10, 0},   {"board_versus_wins", kVersusWins, 0x11, 0},
        {"board_versus_balls", kVersusBalls, 0x12, 0}, {"board_continue", kContinue, 0x01, 0},
        {"board_demo_sound", kDemoSound, 0x03, 0},     {"board_operation", kOperation, 0x0C, 0},
    };
    bool g_inTest = false;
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
        const bool on = FeatureOn("free_play") && !ChoicesLeftOut();
        if (on == (Ram8(kFreePlay) != 0) || (!on && !BoardKeepsFreePlay() && !ChoicesLeftOut())) {
            return;
        }
        SetRam8(kFreePlay, on ? 1 : 0);
        SetRam8(kCoinMode, on ? kCoinModeFreePlay : 0);
        SetRam16(kCoins1, 0x0101); // (one coin a credit)
        SetRam16(kCoins2, 0x0101);
    }
} // namespace

void BoardFrame(Machine &machine) {
    if (machine.frame <= kBootFrames) {
        return; // (the board is checking its RAM, or has yet to read its settings)
    }
    const bool test = machine.testSwitch || Ram8(kTestMenu) != 0;
    if (!(test && g_inTest)) {
        for (size_t n = 0; n < std::size(kSettingsChosen); n++) {
            const Setting &setting = kSettingsChosen[n];
            const int value = test ? -1 : Wanted(setting);
            if (value >= 0) {
                SetRam8(setting.variable, static_cast<uint8_t>(value));
            } else if (g_put[n]) {
                SetRam8(setting.variable, Ram8(kSettings + setting.record));
            }
            g_put[n] = value >= 0;
        }
    }
    g_inTest = test;
    if (!test) {
        FreePlay();
    }
}

void BoardState(Archive &ar) {
    ar.Pod(g_inTest);
    ar.Pod(g_put);
}

void RegisterBoard() {
    Game &game = TheGame();
    constexpr const char *kAsSet = "As the board is set";
    game.pages.push_back({kPage, "", "The board's own settings, as its test menu has them (Configuration): each as the board is set unless "
                                     "chosen here."});
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"board_difficulty", kPage, "Difficulty", "How hard the game is, 1 to 8. A new board: 4.", 0,
                             {kAsSet, "1, easiest", "2", "3", "4", "5", "6", "7", "8, hardest"}});
    game.features.push_back({"board_versus_wins", kPage, "Versus: wins", "How many wins are a match between two players. A new board: 2.", 0,
                             {kAsSet, "1", "2", "3"}});
    game.features.push_back({"board_versus_balls", kPage, "Versus: balls", "How many balls gone win between two players. A new board: 200.", 0,
                             {kAsSet, "100", "200", "300"}});
    game.features.push_back({"board_continue", kPage, "Continue", "Whether a game over can be continued. A new board: on.", 0,
                             {kAsSet, "Off", "On"}});
    game.features.push_back({"board_demo_sound", kPage, "Demo sound", "Whether the attract mode plays sound. A new board: on.", 0,
                             {kAsSet, "Off", "On"}});
    game.features.push_back({"board_operation", kPage, "Lever", "How the gun is turned: to the side the stick is pushed to, any of eight, or "
                                                                "left and right alone. A new board: 8 ways.", 0, {kAsSet, "8 ways", "2 ways"}});
}

} // namespace cps2recomp
