// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Nemo: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a stage, the cheats, the modes
// (modes.cpp, model.cpp) and the music's names (music.cpp). Free play and the board's other settings are DIP switches, in game.cfg.
#include "beat.h"
#include "nemo.h"
#include "state.h"

#include <algorithm>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void ModelBegins(); // model.cpp
std::vector<const char *> StageNames();
int StagePlace(int stage);
bool InGame();

namespace {
    using namespace nemo;

    bool Cheat(const char *name) {
        return InGame() && FeatureOn(name) && !ChoicesLeftOut();
    }
    uint32_t InRam(uint32_t address) {
        return 0xFF0000 | (address & 0xFFFF);
    }

    // --- start at a stage ---

    // The stage a new game begins at, from 0
    int StartStage() {
        if (beat::Viewing()) {
            return beat::ViewedStage();
        }
        return ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
    }
    bool FirstStage(M68K &) {
        ModelBegins();
        if (InGame() && StartStage() != 0) {
            SetRam16(kStage, static_cast<uint16_t>(StagePlace(StartStage())));
        }
        return false;
    }

    // --- the cheats ---

    // A hit on a player whose vitality is made whole first: it is felt, but never the last
    bool Hit(M68K &c) {
        if (Cheat("infinite_health") || beat::Viewing()) {
            const uint32_t player = InRam(c.a[6]);
            SetRam16(player + kVitality, Ram16(kMostVitality));
            SetRam16(player + kVitalityShown, Ram16(kMostVitality));
        }
        return false;
    }
    // "One-hit knockouts": a player's blow has the strength for it
    bool Blow(M68K &c) {
        if (Cheat("one_hit")) {
            SetRam16(InRam(c.a[6]) + kStrength, 0x7FFF);
        }
        return false;
    }
    bool ClockTurn(M68K &c) {
        if (!Cheat("infinite_time") && !beat::Viewing()) {
            return false;
        }
        Return(c);
        return true;
    }

    void Cheats() {
        if (!InGame()) {
            return;
        }
        for (uint32_t n = 0; n < 2; n++) {
            const uint32_t player = kPlayers + n * kPlayerSize;
            if (Ram8(player + kThere) == 0) {
                continue;
            }
            if (Cheat("infinite_lives")) {
                constexpr uint8_t kLivesKept = 3;
                SetRam8(player + kLives, std::max(Ram8(player + kLives), kLivesKept));
            }
            if (Cheat("full_power")) {
                constexpr uint8_t kLongest = 3, kSuperMost = 7;
                SetRam8(player + kReach, kLongest);
                if (Ram8(player + kSuper) == 0) {
                    SetRam8(player + kSuper, 1);
                    SetRam8(player + kFlash, 1);
                }
                SetRam8(player + kSuperLeft, kSuperMost);
            }
        }
    }

    // --- "Straight to the title": the board's start and its ranking run unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
            }
            if (g_title.skipping && (machine.frame > kTitleFrame || (machine.frame > kBootFrames && InGame()) || machine.testSwitch)) {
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
        ar.Mark(0x4E454D4F); // NEMO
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
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the stage chosen.", 0, StageNames()});
    game.features.push_back({"infinite_health", "Cheats", "Infinite vitality", "A hit is felt, but never the last."});
    game.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A life lost comes back at once."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The clock stands still."});
    game.features.push_back({"full_power", "Cheats", "Full power", "The longest sceptre, and super attacks that never run out."});
    game.features.push_back({"one_hit", "Cheats", "One-hit knockouts", "One blow beats most enemies."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kFirstStage, "FirstStage", FirstStage);
    AddHook(kHit, "Hit", Hit);
    AddHook(kBlow, "Blow", Blow);
    AddHook(kClockTurn, "ClockTurn", ClockTurn);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
