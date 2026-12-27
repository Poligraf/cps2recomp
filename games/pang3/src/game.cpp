// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pang! 3: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a stage, the cheats,
// the board's settings (board.cpp), the modes (modes.cpp, model.cpp) and the music's names (music.cpp).
#include "beat.h"
#include "pang3.h"
#include "state.h"

#include <algorithm>
#include <vector>

namespace cps2recomp {

void RegisterBoard(); // board.cpp
void BoardFrame(Machine &machine);
void BoardState(Archive &ar);
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
bool ShowBegun();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
std::vector<const char *> StageNames();

namespace {
    using namespace pang3;

    bool Cheat(const char *name) {
        return FeatureOn(name) && !ChoicesLeftOut();
    }

    // --- start at a stage ---

    // The stage a new game of the Normal mode begins at, from 0
    int StartStage() {
        if (beat::Viewing()) {
            return beat::ViewedStage();
        }
        return ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
    }
    bool FirstStage(M68K &) {
        if (Ram8(kGameOn) != 0 && StartStage() != 0) {
            SetRam8(kStage, static_cast<uint8_t>(StartStage()));
        }
        return false;
    }

    // --- the cheats ---

    // "Invincibility": what touches a player does nothing
    bool PlayerTouched(M68K &c) {
        if (Ram8(kGameOn) == 0 || !(Cheat("invincible") || beat::Viewing())) {
            return false;
        }
        Return(c);
        return true;
    }

    constexpr uint8_t kWeapons[] = {0, kPowerWire, kMissile, kSlantWire}; // (in the choice's order)
    void Cheats() {
        if (Ram8(kGameOn) == 0 || Ram16(kStep) != kStepPlay) {
            return;
        }
        for (uint32_t n = 0; n < 2; n++) {
            const uint32_t player = kPlayers + n * kPlayerSize;
            if (Ram8(player + kThere) != 1 || Ram16(player + kState) != 4) {
                continue;
            }
            constexpr uint8_t kKept = 2;
            if (Cheat("infinite_lives") && Ram8(kLives + n) < kKept) {
                SetRam8(kLives + n, kKept);
            }
            if (const int weapon = ChoicesLeftOut() ? 0 : FeatureValue("weapon"); weapon > 0) {
                SetRam8(player + kWeapon, kWeapons[weapon - 1]);
                if (kWeapons[weapon - 1] == kMissile) {
                    SetRam16(player + kWeaponTime, 0x140);
                }
            }
        }
        if (Cheat("infinite_time") || beat::Viewing()) {
            SetRam8(kSecondFrames, 0x30);
        }
    }

    // --- "Straight to the title": the board's start and its warning run unseen ---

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
            if (g_title.skipping && (ShowBegun() || Ram8(kGameOn) || machine.testSwitch || ++g_title.frames > kSkipMost)) {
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
        BoardFrame(machine);
        Cheats();
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x50414E33); // PAN3
        BoardState(ar);
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    RegisterBoard();
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.",
                             0});
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game of the Normal mode starts at the stage chosen.", 0,
                             StageNames()});
    game.features.push_back({"invincible", "Cheats", "Invincibility", "Neither the balloons nor the animals do anything to the players."});
    game.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "No player's lives run out."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still."});
    game.features.push_back({"weapon", "Cheats", "Weapon", "The players always have this weapon.", 0,
                             {"As the game has it", "Harpoon", "Power wire", "Vulcan missile", "Two slanting wires"}});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kFirstStage, "FirstStage", FirstStage);
    AddHook(kPlayerHit, "PlayerHit", PlayerTouched);
    AddHook(kPlayerMet, "PlayerMet", PlayerTouched);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
