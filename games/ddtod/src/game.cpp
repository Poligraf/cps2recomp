// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dungeons & Dragons: Tower of Doom: what the game's own sources add to the port (see PROGRESS.md): the board's
// settings, free play, the cheats, and what it has of the toolkit's (title.cpp, modes.cpp, music.cpp).
#include "ddtod.h"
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
    using namespace ddtod;

    // --- The board's settings (the Board page), as in the other games: each "As the board is set" unless chosen, and a
    // choice is what the test menu would have set. They go into the variables 001274 fills, as it has filled them (its
    // rts, 0012B4: at the board's start and when the test menu is left); the settings memory is not changed, nor what the
    // test menu shows and saves. 002936 works out the coin chutes' records from them when the show starts.
    constexpr const char *kBoardPage = "Board";
    struct Setting {
        const char *name;
        uint32_t variable;
        const uint8_t *values; // the variable's value for each choice after "As the board is set"
        bool word = false;     // (a word: the value twice, as the language is kept)
    };
    constexpr uint8_t kStartModes[] = {0, 1, 2, 3, 4};
    constexpr uint8_t kDifficulties[] = {0, 1, 2, 3, 4, 5, 6, 7};
    constexpr uint8_t kOffOn[] = {0, 1};
    constexpr uint8_t kLanguages[] = {4, 5, 6, 7, 8};
    constexpr Setting kSettings[] = {
        {"board_player_mode", kSetStartMode, kStartModes}, {"board_difficulty", kSetDifficulty, kDifficulties},
        {"board_continue", kSetContinue, kOffOn},          {"board_demo_sound", kSetDemoSound, kOffOn},
        {"board_language", kSetLanguage, kLanguages, true},
    };
    uint16_t g_board[std::size(kSettings)]; // (the board's own, to put back for its test menu)
    bool g_chosen = false;

    uint16_t Get(const Setting &setting) {
        return setting.word ? Ram16(setting.variable) : Ram8(setting.variable);
    }
    void Put(const Setting &setting, uint16_t value) {
        if (setting.word) {
            SetRam16(setting.variable, value);
        } else {
            SetRam8(setting.variable, static_cast<uint8_t>(value));
        }
    }

    bool SettingsRead(M68K &) {
        g_chosen = false;
        for (size_t n = 0; n < std::size(kSettings); n++) {
            g_board[n] = Get(kSettings[n]);
        }
        for (const Setting &setting : kSettings) {
            const int choice = FeatureValue(setting.name);
            if (choice > 0) {
                const uint8_t value = setting.values[choice - 1];
                Put(setting, setting.word ? static_cast<uint16_t>(value * 0x101) : value);
                g_chosen = true;
            }
        }
        SetRam16(kDifficultyCopy, Ram8(kSetDifficulty)); // (as 001274 copies it)
        return false;
    }

    void RegisterBoard() {
        Game &game = TheGame();
        game.pages.push_back({kBoardPage, "", "The board's own settings, as its test menu has them (System configuration): each as the "
                                              "board is set unless chosen here. Taken when the game starts or is reset."});
        constexpr const char *kAsSet = "As the board is set";
        game.features.push_back({"board_player_mode", kBoardPage, "Players",
                                 "How many can play at once, and whether they share one coin chute or have one each (the test menu's "
                                 "Start mode). A new board: four, a chute each.",
                                 0,
                                 {kAsSet, "Four, a chute each", "Four, one chute", "Three, a chute each", "Three, one chute", "Two, one chute"}});
        // Players in the match, on the host's Online page: as many as the Board page's Players seats (as set: a new
        // board's four)
        game.coopMost = 4;
        game.coopPlayers = [] {
            const int mode = FeatureValue("board_player_mode");
            return mode == 5 ? 2 : mode == 3 || mode == 4 ? 3 : 4;
        };
        game.features.push_back({"board_difficulty", kBoardPage, "Difficulty", "How hard the game is: level 1 (easy) to 8 (hard). A new board: 4.",
                                 0, {kAsSet, "1 (easy)", "2", "3", "4", "5", "6", "7", "8 (hard)"}});
        game.features.push_back({"board_continue", kBoardPage, "Continue", "Whether a player who has fallen can go on with a credit.", 0,
                                 {kAsSet, "Off", "On"}});
        game.features.push_back({"board_demo_sound", kBoardPage, "Demo sound", "Whether the attract mode plays sound.", 0, {kAsSet, "Off", "On"}});
        game.features.push_back({"board_language", kBoardPage, "Language", "The language of the game's words (the European board's own choice).",
                                 0, {kAsSet, "English", "Spanish", "French", "German", "Italian"}});
        AddHook(0x0012B4, "SettingsRead", SettingsRead);
    }

    // Free play is the game's own: each coin chute's flag (+8), which 002936 sets when the coin setting is 9, a value the
    // test menu does not offer and the board's start puts back to 0 (00137C), so the settings memory cannot keep it. Put
    // in while the menu's Free play is on, and taken out when it is switched off; the title then says FREE PLAY, and Start
    // needs no credit, as the board's own free play does.
    void FreePlay(Machine &machine) {
        if (machine.testSwitch) {
            return;
        }
        const uint8_t on = FeatureOn("free_play") && !ChoicesLeftOut() ? 1 : Ram8(kSetCoin) == 9 ? 1 : 0;
        for (int n = 0; n < kChuteCount; n++) {
            SetRam8(Chute(n) + kChuteFreePlay, on);
        }
    }

    void Cheats() {
        if (Ram8(kPhase) != kPhasePlaying || !Ram8(kGameOn)) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t p = Player(n);
            if (Ram8(p + kInPlay) == 0) {
                continue;
            }
            const uint16_t health = Ram16(p + kHealth), most = Ram16(p + kHealthMax);
            if (FeatureOn("infinite_health") && health != 0 && health < most) {
                SetRam16(p + kHealth, most);
            }
            // (BCD: 9,999, more than the shops ask)
            if (FeatureOn("infinite_silver") && Ram32(p + kSilver) < 0x9999) {
                SetRam32(p + kSilver, 0x9999);
            }
        }
        if (FeatureOn("infinite_time") && Ram16(kClockStart) != 0) {
            SetRam16(kClock, Ram16(kClockStart)); // (the clock stays at the stage's start)
        }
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
        // come back when it is left (0012B4)
        if (g_chosen && machine.testSwitch) {
            for (size_t n = 0; n < std::size(kSettings); n++) {
                Put(kSettings[n], g_board[n]);
            }
            g_chosen = false;
        }
        ModesFrame(machine);
        FreePlay(machine);
        if (!ChoicesLeftOut()) {
            Cheats(); // (the cheats are not the board's own game)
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
    game.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's hit points go down."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's hidden clock stands still: no TIME OVER."});
    game.features.push_back({"infinite_silver", "Cheats", "Infinite silver", "Every player always has silver to spend in the shops."});
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
