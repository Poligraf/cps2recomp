// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Willow: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a stage, the cheats, the modes
// (modes.cpp, model.cpp) and the music's names (music.cpp). Free play and the board's other settings are DIP switches, in game.cfg.
#include "beat.h"
#include "state.h"
#include "willow.h"

#include <algorithm>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
int ModelStage(); // model.cpp
std::vector<const char *> StageNames();
void BoxesTested();
int ViewersStage();
void ViewersRoom();
bool InGame();

namespace {
    using namespace willow;

    bool Cheat(const char *name) {
        return InGame() && FeatureOn(name) && !ChoicesLeftOut();
    }
    uint32_t InRam(uint32_t address) {
        return 0xFF0000 | (address & 0xFFFF);
    }

    // --- start at a stage ---

    // The stage a new game begins at, from 0
    int StartStage() {
        if (beat::ModelViewer()) {
            return ModelStage();
        }
        if (beat::StageViewer()) {
            return ViewersStage();
        }
        return ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
    }
    bool FirstStage(M68K &) {
        if (InGame() && StartStage() != 0) {
            SetRam16(kStage, static_cast<uint16_t>(StartStage()));
        }
        return false;
    }

    // ...and what goes with it: the stage viewer has its rooms
    bool FirstStageReady(M68K &) {
        if (InGame() && beat::StageViewer()) {
            ViewersRoom();
        }
        return false;
    }

    // --- the cheats ---

    // A hit on the hero, whose vitality is made whole first: it is felt, but never the last
    bool Hit(M68K &) {
        if (Cheat("infinite_health") || beat::Viewing()) {
            SetRam8(kVitality, Ram8(kMostVitality));
            SetRam8(kVitalityShown, Ram8(kMostVitality));
        }
        return false;
    }
    // "One-hit knockouts": the hero's blows have the strength for it
    void Blows() {
        for (uint32_t n = 0; n < Ram8(kBlows.count); n++) {
            SetRam8(InRam(Ram16(InRam(Ram16(kBlows.at) + 2 * n))) + kStrength, 0xFF);
        }
    }
    // The hit tests with what hurts are to come: everything has had its turn
    bool HitsTested(M68K &) {
        BoxesTested();
        if (Cheat("one_hit")) {
            Blows();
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
        if (!InGame() || Ram16(kStep) != kStepRuns) {
            return;
        }
        if (Cheat("infinite_lives") && Ram8(kWon) == 0) {
            constexpr uint8_t kLivesKept = 3;
            SetRam8(kLives, std::max(Ram8(kLives), kLivesKept));
        }
        if (Cheat("infinite_gold")) {
            constexpr uint32_t kGoldKept = 0x9999; // (BCD)
            SetRam32(kGold, std::max(Ram32(kGold), kGoldKept));
        }
        if (Cheat("full_power")) {
            SetRam8(kSword, kSwordMost);
            SetRam8(kMagic, kMagicMost);
        }
    }

    // --- "Straight to the title": the board's start and its story run unseen ---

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
        ar.Mark(0x57494C57); // WILW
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
    game.features.push_back({"infinite_gold", "Cheats", "Plenty of gold", "Never less than 9999 gold for the shops."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The clock stands still."});
    game.features.push_back({"full_power", "Cheats", "Full power", "The strongest sword and the strongest magic."});
    game.features.push_back({"one_hit", "Cheats", "One-hit knockouts", "One blow beats most enemies."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kFirstStage, "FirstStage", FirstStage);
    AddHook(kFirstStageReady, "FirstStageReady", FirstStageReady);
    AddHook(kHit, "Hit", Hit);
    AddHook(kHitsTested, "HitsTested", HitsTested);
    AddHook(kClockTurn, "ClockTurn", ClockTurn);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
