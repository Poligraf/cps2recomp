// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz Nanairo Dreams: the board's settings, which its settings memory keeps, on a page of the menu, and free play (as the other CPS-2
// games': the game's own variables are given what is chosen, and its test menu its own back).
#include "beat.h"
#include "qndream.h"
#include "state.h"

#include <iterator>

namespace cps2recomp {

bool ChoicesLeftOut(); // modes.cpp

namespace {
    using namespace qndream;

    constexpr const char *kPage = "Board";
    struct Field {
        const char *name;
        uint32_t variable;
    };
    // (each choice after "As the board is set" is the variable's value, from 0)
    constexpr Field kFields[] = {
        {"board_difficulty", kSetDifficulty}, {"board_mistakes", kSetMistakes}, {"board_continue", kSetNoContinue},
        {"board_demo_sound", kSetDemoSound},  {"free_play", kSetCoinMode},
    };

    // The value each variable is to have now (-1: the board's own, left alone)
    int Wanted(const Field &field, uint8_t own) {
        // (attract mode with its sound, score attack with no continue)
        if (field.variable == kSetDemoSound && beat::AttractMode()) {
            return 1;
        }
        if (field.variable == kSetNoContinue && beat::ScoreAttack()) {
            return 1;
        }
        if (field.variable == kSetCoinMode) {
            // (the menu's Free play; off, the operator's coin mode, but for a free play that was the menu's own: with
            // game.cfg's board_free_play the settings memory holds it. Score attack and the viewer begin with no coin)
            if ((FeatureOn("free_play") && !ChoicesLeftOut()) || beat::ScoreAttack() || beat::Viewing()) {
                return kCoinModeFreePlay;
            }
            return (BoardKeepsFreePlay() || ChoicesLeftOut()) && own == kCoinModeFreePlay ? kCoinModeNew : -1;
        }
        return FeatureValue(field.name) - 1;
    }

    // The board's own values, to put back for its test menu and as a mode ends. (Kept with the game's state: they say what
    // the variables in RAM hold, so a state loaded or run-ahead's frame taken back must bring them back with the RAM.)
    struct Kept {
        uint8_t own[std::size(kFields)] = {};
        bool read = false;   // the settings have been read since the board's start: own is theirs
        bool inTest = false; // the test switch was pressed since: the variables are the test menu's
    } g_board;

    // The coin mode, with what the board's start works out from it
    void PutCoinMode(uint8_t mode) {
        const bool freePlay = mode == kCoinModeFreePlay, startTwo = mode == kCoinModeStartTwo;
        SetRam8(kSetCoinMode, mode);
        SetRam8(kFreePlay, freePlay ? 1 : 0);
        SetRam8(kStartTwo, startTwo ? 1 : 0);
        if (!freePlay) { // (as 02FCAC does)
            const uint8_t *entry = ProgramOpcodes(kCoinTable + 2u * mode);
            SetRam16(kCoins, startTwo ? uint16_t(0x0101) : static_cast<uint16_t>(entry[0] << 8 | entry[1]));
        }
    }

    void Put() {
        for (size_t n = 0; n < std::size(kFields); n++) {
            const Field &field = kFields[n];
            const int wanted = Wanted(field, g_board.own[n]);
            const uint8_t value = wanted >= 0 ? static_cast<uint8_t>(wanted) : g_board.own[n];
            if (Ram8(field.variable) == value) {
                continue;
            }
            if (field.variable == kSetCoinMode) {
                PutCoinMode(value);
            } else {
                SetRam8(field.variable, value);
            }
        }
    }

    // 000C20: the settings are in the variables
    bool SettingsRead(M68K &) {
        for (size_t n = 0; n < std::size(kFields); n++) {
            g_board.own[n] = Ram8(kFields[n].variable);
        }
        g_board.read = true;
        g_board.inTest = false;
        Put();
        return false; // (and on with the game's own code)
    }
} // namespace

void BoardFrame(Machine &machine) {
    if (machine.frame <= 1) {
        g_board = Kept();
    }
    if (!g_board.read || g_board.inTest) {
        return;
    }
    if (machine.testSwitch) {
        for (size_t n = 0; n < std::size(kFields); n++) {
            if (kFields[n].variable == kSetCoinMode) {
                PutCoinMode(g_board.own[n]);
            } else {
                SetRam8(kFields[n].variable, g_board.own[n]);
            }
        }
        g_board.inTest = true;
        return;
    }
    Put();
}

void BoardState(Archive &ar) {
    ar.Mark(0x424F4152); // BOAR
    ar.Pod(g_board);
}

void RegisterBoard() {
    Game &game = TheGame();
    game.pages.push_back({kPage, "", "The board's own settings, as its test menu has them (Configuration): each as the board is set "
                                     "unless chosen here."});
    constexpr const char *kAsSet = "As the board is set";
    game.features.push_back({"board_difficulty", kPage, "Difficulty", "How hard the game is. A new board: 3.", 0,
                             {kAsSet, "1, easiest", "2", "3", "4", "5, hardest"}});
    game.features.push_back({"board_mistakes", kPage, "Mistakes", "How many wrong answers end a player's game. A new board: 3.", 0,
                             {kAsSet, "1", "2", "3", "4", "5"}});
    game.features.push_back({"board_continue", kPage, "Continue", "Whether a game over can be continued. A new board: yes.", 0,
                             {kAsSet, "Yes", "No"}});
    game.features.push_back({"board_demo_sound", kPage, "Demo sound", "Whether the attract mode plays sound. A new board: on.", 0,
                             {kAsSet, "Off", "On"}});
    // (the collection's other games have rows of these names with other meanings)
    OwnFeatures({"board_difficulty", "board_continue", "board_demo_sound"});
    AddHook(kSettingsRead, "SettingsRead", SettingsRead);
}

} // namespace cps2recomp
