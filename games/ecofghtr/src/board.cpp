// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Eco Fighters: the board's settings (the Board page), as in the other games: each "As the board is set" unless chosen,
// and a choice is what the test menu would have set. The settings memory is read into the variables (ecofghtr.h) as the
// board starts, and the game works out the coins, the difficulty's tables, the extra ships and the ships from them once,
// from 000136: the choices are put in the variables there. The continue and the demo sound are read where they are used, and
// free play is worked out from the coin mode in every frame (001828), so they are put in after every frame as well. The
// board's own go back in as the test switch is pressed, so that the test menu (which edits the variables and saves them)
// shows and saves the board's own; the start after it takes the choices again.
#include "ecofghtr.h"
#include "state.h"

#include <iterator>

namespace cps2recomp {

bool ChoicesLeftOut(); // modes.cpp
bool AttractModeOn();
bool ScoreModeOn();

namespace {
    using namespace ecofghtr;

    constexpr const char *kPage = "Board";
    struct Field {
        const char *name;
        uint32_t variable;
        bool derived; // (worked out once at the start, from 000136)
    };
    // (each choice after "As the board is set" is the variable's value, from 0)
    constexpr Field kFields[] = {
        {"board_difficulty", kSetDifficulty, true}, {"board_ships", kSetShips, true},          {"board_extend", kSetExtend, true},
        {"board_continue", kSetContinue, false},    {"board_demo_sound", kSetDemoSound, false}, {"free_play", kSetCoinMode, false},
    };

    // The value each variable is to have now (-1: the board's own, left alone)
    int Wanted(const Field &field, uint8_t own) {
        // (attract mode with its sound, a score mode with no continue)
        if (field.variable == kSetDemoSound && AttractModeOn()) {
            return 1;
        }
        if (field.variable == kSetContinue && ScoreModeOn()) {
            return 0;
        }
        if (field.variable == kSetCoinMode) {
            // (the menu's Free play; off, the operator's coin mode, but for a free play that was the menu's own: with
            // game.cfg's board_free_play the settings memory holds it)
            if (FeatureOn("free_play") && !ChoicesLeftOut()) {
                return kCoinModeFreePlay;
            }
            return BoardKeepsFreePlay() && own == kCoinModeFreePlay ? 0 : -1;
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

    void Put(bool derivedToo) {
        for (size_t n = 0; n < std::size(kFields); n++) {
            const Field &field = kFields[n];
            if (field.derived && !derivedToo) {
                continue;
            }
            const int wanted = Wanted(field, g_board.own[n]);
            const uint8_t value = wanted >= 0 ? static_cast<uint8_t>(wanted) : g_board.own[n];
            if (Ram8(field.variable) != value) {
                SetRam8(field.variable, value);
                if (field.variable == kSetCoinMode) {
                    // (the coins a credit takes and the credits they give, for both chutes, as 0015AE has them from its table)
                    const uint16_t coins = static_cast<uint16_t>(Program(kCoinTable)[2 * value] << 8 | Program(kCoinTable)[2 * value + 1]);
                    SetRam16(kCoins1, coins);
                    SetRam16(kCoins2, coins);
                }
            }
        }
    }

    // 000136: the settings are in the variables, and the game is about to work with them
    bool SettingsRead(M68K &) {
        for (size_t n = 0; n < std::size(kFields); n++) {
            g_board.own[n] = Ram8(kFields[n].variable);
        }
        g_board.read = true;
        g_board.inTest = false;
        Put(true);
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
            SetRam8(kFields[n].variable, g_board.own[n]);
        }
        g_board.inTest = true;
        return;
    }
    Put(false);
}

void BoardState(Archive &ar) {
    ar.Mark(0x424F4152); // BOAR
    ar.Pod(g_board);
}

void RegisterBoard() {
    Game &game = TheGame();
    game.pages.push_back({kPage, "", "The board's own settings, as its test menu has them (System Configuration): each as the board is set "
                                     "unless chosen here. Taken when the game starts or is reset."});
    constexpr const char *kAsSet = "As the board is set";
    game.features.push_back({"board_difficulty", kPage, "Difficulty", "How hard the game is, 1 to 8. A new board: 5.", 0,
                             {kAsSet, "1, easiest", "2", "3", "4", "5", "6", "7", "8, hardest"}});
    game.features.push_back({"board_ships", kPage, "Ships", "Ships for each credit (the test menu's initial players). A new board: 3.", 0,
                             {kAsSet, "2", "3", "4", "5"}});
    game.features.push_back({"board_extend", kPage, "Extra ships", "The scores that give an extra ship. A new board: 400,000 and 800,000.", 0,
                             {kAsSet, "400,000 and 800,000", "600,000 and 1,000,000", "Only at 600,000", "None"}});
    game.features.push_back({"board_continue", kPage, "Continue", "Whether a game over can be continued.", 0, {kAsSet, "Off", "On"}});
    game.features.push_back({"board_demo_sound", kPage, "Demo sound", "Whether the attract mode plays sound. A new board: off.", 0,
                             {kAsSet, "Off", "On"}});
    // (the collection's other games have rows of these names with other meanings)
    OwnFeatures({"board_difficulty", "board_ships", "board_extend", "board_demo_sound"});
    AddHook(HookAt(kSettingsRead), "SettingsRead", SettingsRead);
}

} // namespace cps2recomp
