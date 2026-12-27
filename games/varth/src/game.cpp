// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Varth: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at an area, the cheats, the
// modes (modes.cpp) and the music's names (music.cpp). Free play is the board's own, a switch (game.cfg).
#include "shmup.h"
#include "state.h"
#include "varth.h"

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

// Whose lives, bombs or gun have been changed: the panel shows them again at the planes' next turn (bits)
uint8_t g_panelOf = 0;

namespace {
    using namespace varth;

    // --- "Straight to the title": the board's memory test and its warning run unseen ---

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

    // 00C464: a game begins, its area just set to 0: the one wanted is put over it
    bool GameBegins(M68K &) {
        const int area = shmup::WantedStage() >= 0 ? shmup::WantedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (Ram8(kShow) == 0 && area > 0 && area < kAreas) {
            SetRam16(kArea, static_cast<uint16_t>(area));
        }
        return false;
    }

    // 0828A2: a plane (A6) has been hit; 01123A: it is tested against the ground. With invincibility neither counts
    bool Safe(M68K &c) {
        static constexpr const char *kInvincible[kPlayers] = {"invincible", "invincible_2"};
        const int n = (c.a[6] & 0xFFFF) == (Player(1) & 0xFFFF) ? 1 : 0;
        if (Ram8(kShow) != 0 || !((FeatureOn(kInvincible[n]) && CheatsWork()) || shmup::Protected())) {
            return false;
        }
        Return(c);
        return true;
    }

    // "Enemies fall in one hit": an enemy that is tested has no more strength than any shot takes
    bool Tests(M68K &) {
        if (!FeatureOn("one_hit") || !CheatsWork() || !GameOn()) {
            return false;
        }
        for (const Targets &targets : kTargets) {
            const uint32_t list = 0xFF0000 | Ram16(targets.list);
            for (uint32_t n = 0; n < Ram8(targets.count); n++) {
                const uint32_t enemy = 0xFF0000 | Ram16(list + 2 * n);
                if (Ram8(enemy + kThere) == 1 && Ram16(enemy + kStrength) > 1) {
                    SetRam16(enemy + kStrength, 1);
                }
            }
        }
        return false;
    }

    // 01016A: the planes have their turn: what was changed is shown on the panel first
    bool PlanesTurn(M68K &c) {
        for (int n = 0; n < kPlayers; n++) {
            if ((g_panelOf & (1 << n)) != 0 && Ram8(Player(n) + kThere) != 0) {
                for (const uint32_t draws : {kDrawBombs, kDrawLives, kDrawPower}) {
                    OnTheSide(c, draws, Player(n));
                }
            }
        }
        g_panelOf = 0;
        return false;
    }

    void Cheats() {
        if (!GameOn()) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t player = Player(n);
            if (!Flies(n)) {
                continue;
            }
            if (FeatureOn("infinite_bombs") && Ram8(player + kBombs) < kMostBombs) {
                SetRam8(player + kBombs, kMostBombs);
                g_panelOf |= static_cast<uint8_t>(1 << n);
            }
            if (FeatureOn("infinite_lives") && FromBcd(Ram8(player + kLives)) < 3) {
                SetRam8(player + kLives, 3);
                g_panelOf |= static_cast<uint8_t>(1 << n);
            }
            if (FeatureOn("full_power") && Ram16(player + kPower) < kTopPower) {
                SetRam16(player + kPower, kTopPower);
                g_panelOf |= static_cast<uint8_t>(1 << n);
            }
        }
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        if (CheatsWork()) {
            Cheats();
        }
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x56525448); // VRTH
        ar.Pod(g_title);
        ar.Pod(g_panelOf);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    game.vertical = true; // (the monitor stood on end: the port shows the picture upright)
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin: the board's own free play.", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
    game.features.push_back({"start_stage", "Game", "Start at area", "A new game starts at the beginning of the area chosen.", 0, StageNames()});
    game.features.push_back({"invincible", "Cheats", "Invincibility", "Player 1's plane is never lost."});
    game.features.push_back({"invincible_2", "Cheats", "Invincibility, player 2", "Player 2's plane is never lost."});
    game.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A player never has fewer than three planes."});
    game.features.push_back({"infinite_bombs", "Cheats", "Infinite bombs", "Each plane always has its five bombs."});
    game.features.push_back({"full_power", "Cheats", "Full power", "Each plane's gun is always at its highest level."});
    game.features.push_back({"one_hit", "Cheats", "Enemies fall in one hit", "Any shot that hurts an enemy brings it down."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kGameBegins, "GameBegins", GameBegins);
    AddHook(kPlaneHit, "PlaneHit", Safe);
    AddHook(kGroundTest, "GroundTest", Safe);
    AddHook(kPlanesTurn, "PlanesTurn", PlanesTurn);
    AddHook(kTests, "Tests", Tests);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
