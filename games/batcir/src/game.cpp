// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Battle Circuit: what the game's own sources add to the port (see PROGRESS.md): the board's settings, free play, the
// cheats, and what it has of the toolkit's (title.cpp, modes.cpp, music.cpp).
#include "batcir.h"
#include "state.h"

#include <iterator>

namespace cps2recomp {

void RegisterTitle(); // title.cpp
void TitleFrame(Machine &machine);
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace batcir;

    // --- The board's settings (the Board page), as in the other games: each "As the board is set" unless chosen, and a
    // choice is what the test menu would have set. They go into the variables 013990 fills, once it has filled them (its
    // rts, 013B7C: at the board's start); the settings memory is not changed, nor what the test menu shows and saves.
    constexpr const char *kBoardPage = "Board";
    struct Setting {
        const char *name;
        uint32_t variable;
        const uint8_t *values; // the variable's value for each choice after "As the board is set"
    };
    // The chute types, in the Players choice's order (four on one chute first: Enhanced's); the board's own order is 0-7
    // (batcir.h, kSetChutes)
    constexpr uint8_t kChuteTypes[] = {3, 6, 7, 4, 5, 0, 1, 2};
    constexpr uint8_t kFourPlayers[8] = {0, 0, 0, 1, 1, 1, 1, 1}; // (by the board's chute type)
    constexpr uint8_t kDifficulties[] = {0, 1, 2, 3, 4, 5, 6, 7};
    // The extra lives in the Extend choice's order (none first), and the lives in the Lives choice's (fewest first)
    constexpr uint8_t kExtends[] = {7, 0, 1, 2, 3, 4, 5, 6};
    constexpr uint8_t kLives[] = {4, 0, 5, 1, 6, 2, 7, 3};
    constexpr uint8_t kOffOn[] = {0, 1};
    constexpr Setting kSettings[] = {
        {"board_player_mode", kSetChutes, kChuteTypes}, {"board_difficulty", kSetDifficulty, kDifficulties},
        {"board_lives", kSetLives, kLives},             {"board_extend", kSetExtend, kExtends},
        {"board_continue", kSetContinue, kOffOn},       {"board_demo_sound", kSetDemoSound, kOffOn},
    };
    uint8_t g_board[std::size(kSettings)]; // (the board's own, to put back for its test menu)
    bool g_chosen = false;

    bool SettingsRead(M68K &) {
        g_chosen = false;
        for (size_t n = 0; n < std::size(kSettings); n++) {
            g_board[n] = Ram8(kSettings[n].variable);
        }
        for (const Setting &setting : kSettings) {
            const int choice = FeatureValue(setting.name);
            if (choice > 0) {
                SetRam8(setting.variable, setting.values[choice - 1]);
                g_chosen = true;
            }
        }
        return false;
    }

    void RegisterBoard() {
        Game &game = TheGame();
        game.pages.push_back({kBoardPage, "", "The board's own settings, as its test menu has them (Configuration): each as the board is "
                                              "set unless chosen here. Taken when the game starts or is reset."});
        constexpr const char *kAsSet = "As the board is set";
        // (Enhanced chooses the first after "As the board is set": four players, one chute)
        game.features.push_back({"board_player_mode", kBoardPage, "Players",
                                 "How many can play at once, and their coin chutes (the test menu's Chute type: with Multi, each chute's "
                                 "credits are its players' own). A new board is set for two on two chutes; Enhanced lets four play.",
                                 kFeatureEnhanced,
                                 {kAsSet, "Four, one chute", "Four, four chutes", "Four, four chutes (multi)", "Four, two chutes",
                                  "Four, two chutes (multi)", "Two, one chute", "Two, two chutes", "Two, two chutes (multi)"}});
        // Players in the match, on the host's Online page: as many as the Board page's Players seats (as set: a new
        // board's two)
        game.coopMost = 4;
        game.coopPlayers = [] {
            const int mode = FeatureValue("board_player_mode");
            return mode == 0 ? 2 : kFourPlayers[kChuteTypes[mode - 1]] ? 4 : 2;
        };
        game.features.push_back({"board_difficulty", kBoardPage, "Difficulty", "How hard the game is: 1 (easy) to 8 (hard). A new board: 4.", 0,
                                 {kAsSet, "1 (easy)", "2", "3", "4", "5", "6", "7", "8 (hard)"}});
        game.features.push_back({"board_lives", kBoardPage, "Lives",
                                 "The lives a player starts with, and has after a continue (the test menu's Number of players). A new "
                                 "board: 2 and 2.",
                                 0,
                                 {kAsSet, "1, continue 1", "1, continue 2", "2, continue 2", "2, continue 3", "3, continue 3",
                                  "3, continue 4", "5, continue 5", "5, continue 6"}});
        game.features.push_back({"board_extend", kBoardPage, "Extra lives", "The scores that give a player another life. A new board: none.", 0,
                                 {kAsSet, "None", "Only at 500,000", "Only at 800,000", "Only at 1,200,000", "At 500,000, then every 600,000",
                                  "Every 800,000", "At 1,200,000, then every 1,000,000", "At 1,500,000, then every 1,200,000"}});
        game.features.push_back({"board_continue", kBoardPage, "Continue", "Whether a player who has fallen can go on with a credit.", 0,
                                 {kAsSet, "Off", "On"}});
        game.features.push_back({"board_demo_sound", kBoardPage, "Demo sound", "Whether the attract mode plays sound. A new board: on.", 0,
                                 {kAsSet, "Off", "On"}});
        AddHook(kSettingsCopied, "SettingsRead", SettingsRead);
    }

    // Free play is the board's own: the coin mode 24 (its test menu's last). The settings memory holds it (game.cfg's
    // board_free_play) and the board's start makes of it the flag and the chutes' coin words (batcir.h); as the menu's
    // Free play is switched while the game runs, those are put as the start would have put them, at once, and off puts
    // back a new board's (coin mode 0, one coin a credit). The test menu has its own say meanwhile, and saves what it is
    // left with. The menu's modes take it out while they run (in RAM only: the settings memory keeps it): score attack
    // puts in a credit and presses Start until the game takes it.
    void FreePlay(Machine &machine) {
        if (machine.testSwitch) {
            return;
        }
        const bool on = FeatureOn("free_play") && !ChoicesLeftOut();
        if (on == (Ram8(kSetCoin) == kSetCoinFreePlay) && on == (Ram8(kFreePlay) != 0)) {
            return;
        }
        SetRam8(kSetCoin, on ? kSetCoinFreePlay : 0);
        SetRam8(kFreePlay, on ? 1 : 0);
        for (uint32_t word : kCoinsWord) {
            SetRam16(word, 0x0101);
        }
    }

    void Cheats() {
        if (Ram8(kPhase) != kPhasePlaying || !FeatureOn("infinite_health")) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t p = Player(n);
            if (!(Ram8(kPlayersIn) & (1 << n))) {
                continue;
            }
            const uint16_t health = Ram16(p + kHealth), most = Ram16(p + kHealthMax);
            if (health != 0 && health < most) {
                SetRam16(p + kHealth, most);
                SetRam16(p + kHealthShown, most);
            }
        }
    }

    // 0035B8: the stage's LIMIT TIME counted down a frame (batcir.h): not, while the clock stands still
    bool LimitCounts(M68K &c) {
        if (!FeatureOn("infinite_time") || ChoicesLeftOut()) {
            return false;
        }
        Return(c);
        return true;
    }

    // What the sources keep from one frame to the next, with the machine's state: which of the variables in RAM hold the
    // player's choices, and the board's own to put back for the test menu. Without them a state loaded in a program
    // started afresh would have its test menu save the choices as the board's.
    void State(Archive &ar) {
        ModesState(ar);
        ar.Bytes(g_board, sizeof g_board);
        ar.Pod(g_chosen);
    }

    void Frame(Machine &machine) {
        // The test menu shows and saves the variables: the board's own go back while its switch is held, and the choices
        // come back when the board starts again
        if (g_chosen && machine.testSwitch) {
            for (size_t n = 0; n < std::size(kSettings); n++) {
                SetRam8(kSettings[n].variable, g_board[n]);
            }
            g_chosen = false;
        }
        ModesFrame(machine);
        FreePlay(machine); // (free play and the cheats are not the board's own game: out while a mode runs)
        if (!ChoicesLeftOut()) {
            Cheats();
        }
        TitleFrame(machine);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    RegisterBoard();
    RegisterTitle();
    RegisterModes();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's LIMIT TIME stands still."});
    AddHook(kLimitCount, "LimitCounts", LimitCounts);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
