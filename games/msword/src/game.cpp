// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magic Sword: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a floor, the cheats,
// the modes (modes.cpp, model.cpp) and the music's names (music.cpp). Free play and the board's other settings are DIP switches,
// in game.cfg.
#include "beat.h"
#include "msword.h"
#include "state.h"

#include <algorithm>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
int FloorOf(int n);
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
std::vector<const char *> FloorNames();

namespace {
    using namespace msword;

    bool Cheat(const char *name) {
        return FeatureOn(name) && !ChoicesLeftOut();
    }
    bool Playing() {
        return Ram8(kGameOn) != 0 && Ram16(kStep) == kStepPlay;
    }

    // --- start at a floor ---

    // The floor a new game begins at in place of the board's choice of eight (-1: as the board has it)
    int StartFloor() {
        if (Ram8(kGameOn) == 0) {
            return -1;
        }
        if (beat::Viewing()) {
            return FloorOf(beat::ViewedStage());
        }
        const int chosen = ChoicesLeftOut() ? 0 : FeatureValue("start_floor");
        return chosen == 0 ? -1 : FloorOf(chosen - 1);
    }
    bool FloorChoice(M68K &c) {
        if (StartFloor() < 0) {
            return false;
        }
        c.pc = kFloorChosen;
        return true;
    }
    // The floor is put in, and the game's own routine gives the players what they would have by it
    bool FloorChosen(M68K &c) {
        const int floor = StartFloor();
        if (floor < 0 || Ram8(kFloor) == floor) {
            return false;
        }
        SetRam8(kFloor, static_cast<uint8_t>(floor));
        SetRam8(kFloorNumber, Program(kFloorNumbers + static_cast<uint32_t>(floor))[0]);
        c.a[7] -= 4;
        c.Write(c.a[7], 2, kFloorChosen);
        c.pc = kKitGiven;
        return true;
    }

    // --- the cheats ---

    // "One-hit knockouts": what a blow takes is all there is
    bool Blow(M68K &c) {
        if (Cheat("one_hit") && Ram8(kGameOn) != 0) {
            c.d[0] = (c.d[0] & 0xFFFF0000u) | 0xFFFF;
        }
        return false;
    }

    void Cheats() {
        if (!Playing()) {
            return;
        }
        for (uint32_t n = 0; n < 2; n++) {
            const uint32_t player = kPlayers + n * kPlayerSize;
            if (Ram8(player + kThere) != 1) {
                continue;
            }
            const uint16_t vitality = Ram16(player + kVitality);
            if ((Cheat("infinite_health") || beat::Viewing()) && vitality != 0xFFFF && vitality < Ram16(kVitalityMost)) {
                SetRam16(player + kVitality, Ram16(kVitalityMost));
                SetRam16(player + kVitalityShown, Ram16(kVitalityMost));
            }
            if (Cheat("full_power")) {
                SetRam8(player + kPower, 0x60);
            }
            if (Cheat("infinite_keys")) {
                for (uint32_t key = 0; key < 3; key++) {
                    SetRam8(player + kKeys + key, 9);
                }
            }
        }
        if (Cheat("infinite_time") || beat::Viewing()) {
            SetRam8(kTimeFrames, 6);
        }
    }

    // --- "Straight to the title": the board's start and its warning run unseen ---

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
            if (g_title.skipping && (machine.frame > kTitleFrame || Ram8(kGameOn) || machine.testSwitch)) {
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
        ar.Mark(0x4D535752); // MSWR
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
    std::vector<const char *> floors = FloorNames();
    floors.insert(floors.begin(), "As the board has it");
    game.features.push_back({"start_floor", "Game", "Start at floor",
                             "A new game starts at the floor chosen, any of the 50, with a companion of a level to match, in place of "
                             "the board's choice of eight. Two ways go up from floor 29 to 33 and from floor 41 to 46.",
                             0, floors});
    game.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The floor's clock stands still."});
    game.features.push_back({"infinite_keys", "Cheats", "Infinite keys", "There are always keys of every kind."});
    game.features.push_back({"full_power", "Cheats", "Full power", "The gauge is always full: every blow is the strongest, with its magic."});
    game.features.push_back({"one_hit", "Cheats", "One-hit knockouts", "Any blow beats whoever it lands on, a boss too."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kFloorChoice, "FloorChoice", FloorChoice);
    AddHook(kFloorChosen, "FloorChosen", FloorChosen);
    AddHook(kBlow1, "Blow1", Blow);
    AddHook(kBlow2, "Blow2", Blow);
    AddHook(kBlow3, "Blow3", Blow);
    AddHook(kBlow4, "Blow4", Blow);
    AddHook(kBlow5, "Blow5", Blow);
    AddHook(kBlow6, "Blow6", Blow);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
