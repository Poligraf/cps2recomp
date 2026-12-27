// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Eco Fighters: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title, the
// cheats, start at stage, and the modes (modes.cpp).
#include "ecofghtr.h"
#include "shmup.h"
#include "state.h"

namespace cps2recomp {

void RegisterBoard(); // board.cpp
void BoardFrame(Machine &machine);
void BoardState(Archive &ar);
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
bool PlayingNow();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void SetArm(int n, int level);

namespace {
    using namespace ecofghtr;

    // "Straight to the title": the board's start, its warnings, the logos and the story run unseen, until the title (or a
    // game). (Kept with the state, as everything that changes while the game runs: online play runs frames again from it.)
    struct Title {
        bool skipping = false, fast = false;
        int32_t frames = 0;
    } g_title;

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
                g_title.frames = 0;
            }
            const uint16_t step = Ram16(kStep);
            const bool there = step != kStepStart && step != kStepShow;
            if (g_title.skipping && (there || machine.testSwitch || ++g_title.frames > 6000)) {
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

    const char *const kInvincible[kPlayers] = {"invincible", "invincible_2"};

    // A ship is out of harm: the cheat, or a mode running the game unseen
    bool Invincible(int n) {
        return (FeatureOn(kInvincible[n]) && CheatsWork()) || shmup::Protected();
    }

    // 0641E4: a ship (A6) was hit: with invincibility it goes on being flown, as the game's own switch for its makers has it
    // (what hit it is spent as the game had it). Only as it is hit: a ship already blowing up goes on doing so.
    bool ShipHit(M68K &c) {
        const uint32_t ship = c.a[6] | 0xFF000000u;
        for (int n = 0; n < kPlayers; n++) {
            if ((ship & 0xFFFFFF) == Player(n) && Ram8(Player(n) + kShipPart) == 0 && Invincible(n)) {
                c.pc = kShipUnhurt;
                return true;
            }
        }
        return false;
    }

    // 0071E4: a game's start has put the first stage in; the stage chosen goes in instead
    bool GameBegins(M68K &) {
        const int stage = shmup::WantedStage() >= 0 ? shmup::WantedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (stage > 0 && stage < kStages) {
            SetRam16(kStage, static_cast<uint16_t>(stage + 1));
        }
        return false;
    }

    // A player's weapon is about to take its strength from what it touched (A6): with one hit, that has none left
    bool WeaponHits(M68K &c) {
        if (FeatureOn("one_hit") && CheatsWork()) {
            c.bus.Write16(c.a[6] + kStrength, 0);
        }
        return false;
    }

    void Cheats() {
        if (!PlayingNow()) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            if (Ram8(Player(n) + kPlayerStep) != kInPlay) {
                continue;
            }
            const uint32_t ships = kShips + static_cast<uint32_t>(n);
            if (FeatureOn("infinite_ships") && Ram8(ships) < 1) {
                SetRam8(ships, 1);
            }
            if (FeatureOn("full_arm") && Ram8(Player(n) + kArmLevel) < kMostArm) {
                SetArm(n, kMostArm);
            }
        }
    }

    void Frame(Machine &machine) {
        BoardFrame(machine);
        ModesFrame(machine);
        if (CheatsWork()) {
            Cheats();
        }
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x45434F46); // ECOF
        ar.Pod(g_title);
        BoardState(ar);
    }
} // namespace

// Player n's arm put at a level (1 to 5), and the panel with it, as 08FBF4 writes it as a ship comes in
void SetArm(int n, int level) {
    SetRam8(Player(n) + kArmLevel, static_cast<uint8_t>(level));
    const uint32_t cell = n == 0 ? kArmCell1 : kArmCell2;
    const bool most = level >= kMostArm;
    const uint16_t tiles[3] = {static_cast<uint16_t>(most ? 'M' : '0' + level), most ? uint16_t('A') : kArmBlank, most ? uint16_t('X') : kArmBlank};
    for (uint32_t k = 0; k < 3; k++) {
        SetRam16(cell + k * kArmCellSize, tiles[k]);
        SetRam16(cell + k * kArmCellSize + 2, k == 0 || most ? kArmCellColour : kArmBlankColour);
    }
}

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    RegisterBoard();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets.",
                             0});
    game.features.push_back({"infinite_ships", "Cheats", "Infinite ships", "A player who loses a ship always has another."});
    game.features.push_back({"full_arm", "Cheats", "Full arm level", "The arm's weapon is always at its highest level."});
    game.features.push_back({"one_hit", "Cheats", "One-hit enemies", "Every enemy, and every part of a boss, falls to the first hit."});
    game.features.push_back({"invincible", "Cheats", "Invincibility", "Player 1's ship is never hit."});
    game.features.push_back({"invincible_2", "Cheats", "Invincibility, player 2", "Player 2's ship is never hit."});
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                             {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7"}});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(HookAt(kGameBegins), "GameBegins", GameBegins);
    AddHook(HookAt(kShipHit), "ShipHit", ShipHit);
    AddHook(HookAt(kArmHits1), "WeaponHits", WeaponHits);
    AddHook(HookAt(kArmHits2), "WeaponHits", WeaponHits);
    AddHook(HookAt(kShotHits), "WeaponHits", WeaponHits);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
