// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate: the board's settings (the Board page), as in the other games: each "As the board is set" unless
// chosen, and a choice is what the test menu would have set. The game plays by the variables its settings record is
// copied into as the board starts (wof.h, kSet...): a choice is put in them before every frame, and the board's own
// while the test switch is held, so that the test menu shows and saves the board's own.
//
// The coin set-up (010756) works the rest out from them (the players and chutes, the extend's scores, the lives): the
// choices are in before the board's start runs it, and when a game begins with choices made, it is run again so that a
// choice made meanwhile counts.
#include "beat.h"
#include "wof.h"

#include <algorithm>
#include <iterator>

namespace cps2recomp {

void SetFourPlayers(bool on); // four.cpp

namespace {
    using namespace wof;

    constexpr const char *kPage = "Board";
    constexpr int kFourOneChute = 4; // (the Players choices: "Four, one chute", then "Four, a chute each")
    struct Field {
        const char *name;
        uint32_t variable;
        uint32_t record; // (its byte in the settings record)
    };
    constexpr Field kFields[] = {
        {"board_player_mode", kSetPlayers, 0x0D}, {"board_difficulty", kSetDifficulty, 0x0E},
        {"board_lives", kSetLives, 0x0F},         {"board_extend", kSetExtend, 0x10},
        {"board_continue", kSetContinue, 0x09},   {"board_demo_sound", kSetDemoSound, 0x0A},
    };

    // The value each variable is to have now (-1: the board's own, left alone)
    int Wanted(const Field &field) {
        // (attract mode with its sound, and score attack with no continue: beat/beat.h)
        if (field.variable == kSetDemoSound && beat::AttractMode()) {
            return 1;
        }
        if (field.variable == kSetContinue && beat::ScoreAttack()) {
            return 0;
        }
        const int choice = FeatureValue(field.name);
        // (four, the port's own: three's settings, and a fourth: four.cpp)
        if (field.variable == kSetPlayers && choice >= kFourOneChute) {
            return choice == kFourOneChute ? 1 : 0;
        }
        return choice > 0 ? choice - 1 : -1;
    }

    bool PutChoices() {
        bool chosen = false;
        SetFourPlayers(FeatureValue("board_player_mode") >= kFourOneChute);
        for (const Field &field : kFields) {
            const int value = Wanted(field);
            if (value >= 0) {
                SetRam8(field.variable, static_cast<uint8_t>(value));
                chosen = true;
            }
        }
        return chosen;
    }

    // 010756: the board's start has its settings in their variables, and the coin set-up works out the rest next
    bool CoinSetUp(M68K &) {
        PutChoices();
        return false;
    }

    // 00ADB6: a game begins (step 0), before it takes its lives: the coin set-up again with the choices, if any are
    // made
    bool GameStarts(M68K &c) {
        if (PutChoices()) {
            // (the game goes on here as it would have: its registers and its place as they were)
            uint32_t d[8], a[8];
            std::copy(std::begin(c.d), std::end(c.d), d);
            std::copy(std::begin(c.a), std::end(c.a), a);
            const uint32_t pc = c.pc;
            const uint8_t freePlay = Ram8(kFreePlay), chuteEach = Ram8(kChuteEach);
            Call(c, kCoinSetUp);
            if (FeatureOn("free_play") && !beat::AttractMode() && !beat::ScoreAttack() && !beat::Viewing()) {
                SetRam8(kFreePlay, freePlay); // (free play is game.cpp's)
                SetRam8(kChuteEach, chuteEach);
            }
            std::copy(d, d + 8, std::begin(c.d));
            std::copy(a, a + 8, std::begin(c.a));
            c.pc = pc;
        }
        return false;
    }
} // namespace

void BoardFrame(Machine &machine) {
    if (machine.testSwitch) {
        // (the board's own, for the test menu to show and keep)
        for (const Field &field : kFields) {
            if (Wanted(field) >= 0) {
                SetRam8(field.variable, Ram8(kSettings + field.record));
            }
        }
        return;
    }
    PutChoices();
}

void RegisterBoard() {
    Game &game = TheGame();
    game.pages.push_back({kPage, "",
                          "The board's own settings, as its test menu has them (Configuration): each as the board is "
                          "set unless chosen here."});
    constexpr const char *kAsSet = "As the board is set";
    game.features.push_back({"board_player_mode", kPage, "Players",
                             "How many can play at once, and whether they share one coin chute or have one each. A new "
                             "board: three, a chute each. Four is the port's own: the game was made for three.",
                             0,
                             {kAsSet, "Three, a chute each", "Three, one chute", "Two, one chute", "Four, one chute",
                              "Four, a chute each"}});
    // Players in the match, on the host's Online page: as many as this game's sources say (Game::coopMost), up to what the
    // Board page's Players seats; two unless chosen. Two at one machine (People at this machine) sit side by side.
    game.coopMost = 4;
    game.coopPlayers = [] {
        const int mode = FeatureValue("board_player_mode");
        return mode >= kFourOneChute ? 4 : mode == 3 ? 2 : 3; // (as set: a new board's three)
    };
    game.features.push_back({"board_difficulty", kPage, "Difficulty", "How hard the game is. A new board: 3, normal.", 0,
                             {kAsSet, "0, extra easy", "1, very easy", "2, easy", "3, normal", "4, hard", "5, very hard",
                              "6, extra hard", "7, hardest"}});
    game.features.push_back({"board_lives", kPage, "Lives",
                             "Lives on Start, and on a continue. A new board: two and two.", 0,
                             {kAsSet, "1, continue 1", "2, continue 2", "3, continue 3", "4, continue 4", "1, continue 2",
                              "2, continue 3", "3, continue 4", "4, continue 5"}});
    game.features.push_back({"board_extend", kPage, "Extend", "The scores that give a life. A new board: 300,000.", 0,
                             {kAsSet, "None", "100,000", "300,000", "100,000, 300,000, 500,000 and 1,000,000"}});
    game.features.push_back({"board_continue", kPage, "Continue", "Whether a game over can be continued.", 0,
                             {kAsSet, "Off", "On"}});
    game.features.push_back({"board_demo_sound", kPage, "Demo sound", "Whether the attract mode plays sound.", 0,
                             {kAsSet, "Off", "On"}});
    AddHook(HookAt(kCoinSetUp), "CoinSetUp", CoinSetUp);
    AddHook(HookAt(kGameStarts), "GameStarts", GameStarts);
}

} // namespace cps2recomp
