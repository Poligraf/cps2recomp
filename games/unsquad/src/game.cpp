// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// U.N. Squadron: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a mission, the
// cheats, the modes (modes.cpp) and the music's names (music.cpp). Free play is the board's own, a switch (game.cfg).
#include "unsquad.h"
#include "shmup.h"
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
std::vector<const char *> StageNames();

namespace {
    using namespace unsquad;

    // --- "Straight to the title": the board's memory test runs unseen ---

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
            if (g_title.skipping && (machine.frame > kBootFrames || machine.testSwitch)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // The cheats work in the board's own game and in training mode; the other modes leave them out (their scores are kept)
    bool CheatsWork() {
        return !ChoicesLeftOut() || shmup::Practice();
    }

    // 001CFE: a game begins, its mission 0: the one wanted is put over it
    bool GameBegins(M68K &) {
        const int mission = shmup::WantedStage() >= 0 ? shmup::WantedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (mission > 0 && mission < kMissions) {
            SetRam8(kMission, static_cast<uint8_t>(mission));
            if (mission == kSpecial) {
                SetRam8(kSpecialAfter, 2); // (as when it comes after the third: the fourth is next)
            }
        }
        return false;
    }

    // 004E30: the mission after this one is looked up. The USA game never plays the special one, and has no next for it: a start at it
    // goes on from the one it came after, as the Japanese game does
    bool NextMission(M68K &) {
        if (Ram8(kMission) == kSpecial) {
            SetRam8(kMission, Ram8(kSpecialAfter));
        }
        return false;
    }

    // "Enemies fall in one hit": one that a shot has just hit has no more left than any shot takes
    bool ShotHits(M68K &c) {
        const uint32_t enemy = 0xFF0000 | (c.a[0] & 0xFFFF);
        if (FeatureOn("one_hit") && CheatsWork() && Ram16(enemy + kStrength) > 1) {
            SetRam16(enemy + kStrength, 1);
        }
        return false;
    }

    // The special weapon each player had after the last frame, and how many of it
    struct Weapons {
        uint8_t weapon[kPlayers] = {};
        uint16_t left[kPlayers] = {};
    } g_weapons;

    void Cheats() {
        const uint8_t step = Ram8(kStep);
        const bool playing = GameOn() && step == kStepPlay;
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t player = Player(n);
            if (!GameOn() || Ram8(player + kThere) == 0) {
                g_weapons.weapon[n] = 0;
                continue;
            }
            // (one already beaten keeps to it: it is only filled while there is some)
            const uint16_t full = static_cast<uint16_t>(FullVitality(n)), vitality = Ram16(player + kStrength);
            if ((FeatureOn("infinite_vitality") || shmup::Protected()) && playing && vitality > 0 && vitality < full) {
                SetRam16(player + kStrength, full);
            }
            if (shmup::Protected() && playing && Flies(n)) {
                SetRam8(player + kSafe, 0xFF);
            }
            if (FeatureOn("full_power") && playing && Ram8(player + kLevel) < kTopLevel) {
                SetLevel(n, kTopLevel);
            }
            const uint8_t weapon = Ram8(player + kWeapon);
            const uint16_t left = Ram16(player + kWeaponLeft);
            if (FeatureOn("infinite_weapons") && playing && weapon == g_weapons.weapon[n] && left < g_weapons.left[n]) {
                SetRam16(player + kWeaponLeft, g_weapons.left[n]);
            }
            g_weapons.weapon[n] = weapon;
            g_weapons.left[n] = Ram16(player + kWeaponLeft);
            // (in the shop alone: at the game's end the money left goes into the score)
            if (FeatureOn("full_purse") && step == kStepShop) {
                for (uint32_t digit = 3; digit < 6; digit++) {
                    SetRam8(player + kMoney + digit, 9);
                }
            }
        }
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        if (CheatsWork() || shmup::Protected()) {
            Cheats();
        }
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x554E5351); // UNSQ
        ar.Pod(g_title);
        ar.Pod(g_weapons);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin: the board's own free play.",
                             kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.",
                             0});
    game.features.push_back({"start_stage", "Game", "Start at mission", "A new game starts at the mission chosen, with its shop before it.", 0,
                             StageNames()});
    game.features.push_back({"infinite_vitality", "Cheats", "Infinite vitality", "No player's vitality goes down."});
    game.features.push_back({"infinite_weapons", "Cheats", "Infinite special weapons",
                             "The special weapon bought in the shop never runs out."});
    game.features.push_back({"full_power", "Cheats", "Full power", "Each plane's gun is always at its highest level."});
    game.features.push_back({"full_purse", "Cheats", "A full purse", "Each player always has $999,000 in the shop."});
    game.features.push_back({"one_hit", "Cheats", "Enemies fall in one hit", "Any shot that hurts an enemy brings it down."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kGameBegins, "GameBegins", GameBegins);
    AddHook(kNextMission, "NextMission", NextMission);
    AddHook(kHitBoth, "HitBoth", ShotHits);
    AddHook(kHitSpends, "HitSpends", ShotHits);
    AddHook(kHitOnce, "HitOnce", ShotHits);
    AddHook(kHitThrough, "HitThrough", ShotHits);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
