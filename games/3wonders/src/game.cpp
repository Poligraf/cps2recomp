// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Three Wonders: what the game's own sources add to the port (see PROGRESS.md): straight to the title, a start at any stage of the three
// games, the cheats, the modes (modes.cpp, model.cpp) and the music's names (music.cpp). Free play and the board's other settings are
// DIP switches, in game.cfg.
#include "beat.h"
#include "state.h"
#include "wonders.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
std::vector<const char *> StageNames(int game);
int ViewedStageOf(int game);
bool ShowBegun();
bool InGame();
bool InStage();

namespace {
    using namespace wonders;

    bool Cheat(const char *name) {
        return InGame() && FeatureOn(name) && !ChoicesLeftOut();
    }

    // --- start at a stage ---

    constexpr const char *kStarts[kGames] = {"start_wanderers", "start_chariot", "start_dont_pull"};

    // A game is set up at its first stage: at the one chosen
    template <int kWhich> bool FirstStage(M68K &) {
        if (InGame()) {
            const int stage = beat::Viewing() ? ViewedStageOf(kWhich) : ChoicesLeftOut() ? 0 : FeatureValue(kStarts[kWhich]);
            if (stage > 0) {
                SetRam8(kWhich == kDontPull ? kRound : kStage, static_cast<uint8_t>(stage));
                if (kWhich == kDontPull && stage >= kHalf) {
                    SetRam8(kSecondHalf, 1);
                }
            }
        }
        return false;
    }

    // --- the cheats ---

    bool Invincible() {
        return Cheat("invincible") || (InGame() && beat::Viewing());
    }
    // The board's test mode as the game reads it from its switches (D0), each frame: on for "Invincibility"
    bool TestMode(M68K &c) {
        if (Invincible()) {
            c.d[0] = (c.d[0] & ~0xFFu) | 1;
        }
        return false;
    }
    // Chariot: a player (A0) is lost, which the test mode has only a wall do that pushes him out of the picture: he stays in it
    bool ChariotLost(M68K &c) {
        if (!Invincible()) {
            return false;
        }
        static constexpr int kLeast = 0x18, kMost = kLeast + 0xD8;
        const uint32_t player = c.a[0] & 0xFFFFFF;
        const auto kept = [player](uint32_t at, int most) {
            SetRam16(player + at, static_cast<uint16_t>(std::clamp<int>(static_cast<int16_t>(Ram16(player + at)), kLeast, most)));
        };
        kept(kX, 0x180);
        kept(kY, kMost);
        SetRam16(player + kHarmTaken, 0);
        c.pc = kChariotGoesOn;
        return true;
    }

    void Cheats() {
        if (!InStage()) {
            return;
        }
        for (uint32_t n = 0; n < 2; n++) {
            constexpr uint8_t kLivesKept = 3;
            if (Cheat("infinite_lives") && (Ram8(kPlayersIn) >> n & 1) != 0 && Ram8(kLives + n) < kLivesKept) {
                SetRam8(kLives + n, kLivesKept);
            }
            const uint32_t player = kPlayers + n * kPlayerSize;
            if (Cheat("full_power") && Ram8(kGame) == kChariot && Ram8(player + kThere) != 0) {
                constexpr uint16_t kTailFull = 6;
                constexpr uint8_t kWingsMost = 2;
                SetRam16(player + kTail, std::max(Ram16(player + kTail), kTailFull));
                SetRam8(player + kWings, std::max(Ram8(player + kWings), kWingsMost));
            }
        }
        if (Cheat("infinite_time") || beat::Viewing()) {
            if (Ram8(kGame) == kDontPull) {
                SetRam16(kRoundClock, 0);
            } else if (Ram8(kGame) == kWanderers) {
                SetRam8(kStageClock, kStageSecond);
            }
        }
    }

    // --- "Straight to the title": the board's checks, its warning and its first pictures run unseen ---

    struct Title {
        bool skipping = false, fast = false;
        int32_t frames = 0;
    } g_title;
    constexpr int32_t kSkipMost = 3000; // frames after which the skipping is given up

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
                g_title.frames = 0;
            }
            if (g_title.skipping && (ShowBegun() || InGame() || machine.testSwitch || ++g_title.frames > kSkipMost)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        Cheats();
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x33574F4E); // 3WON
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin: the board's own free play.",
                             kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.",
                             0});
    game.features.push_back({kStarts[kWanderers], "Game", "Midnight Wanderers: start at", "A new game starts at the stage chosen.", 0,
                             StageNames(kWanderers)});
    game.features.push_back({kStarts[kChariot], "Game", "Chariot: start at", "A new game starts at the stage chosen.", 0,
                             StageNames(kChariot)});
    game.features.push_back({kStarts[kDontPull], "Game", "Don't Pull: start at", "A new game starts at the round chosen.", 0,
                             StageNames(kDontPull)});
    game.features.push_back({"invincible", "Cheats", "Invincibility", "Nothing harms the players, in any of the three games."});
    game.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A life lost comes back at once."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The clocks of Midnight Wanderers and Don't Pull stand still."});
    game.features.push_back({"full_power", "Cheats", "Full power", "Chariot: the longest tail and both wings."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kWanderersSet, "WanderersStage", FirstStage<kWanderers>);
    AddHook(kChariotSet, "ChariotStage", FirstStage<kChariot>);
    AddHook(kTestMode, "TestMode", TestMode);
    AddHook(kChariotLost, "ChariotLost", ChariotLost);
    AddHook(kDontPullSet, "DontPullRound", FirstStage<kDontPull>);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
