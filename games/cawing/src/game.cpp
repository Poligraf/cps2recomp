// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Carrier Air Wing: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a mission, the
// cheats, the modes (modes.cpp) and the music's names (music.cpp). Free play is the board's own, a switch (game.cfg).
#include "cawing.h"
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
    using namespace cawing;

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

    constexpr uint32_t kFullPurse = 0x00090000; // (decimal)

    // What a player who joins a game at a mission has (003E56's tables): the POW taken, a byte, and the money, in hundreds
    constexpr uint32_t kJoins = 0x004176, kJoinsSize = 4, kPowOfLevel = 0x04C4D6;

    // 003ACE: a game begins, at mission D0: the one wanted, with what a player who joined there would have
    bool GameBegins(M68K &c) {
        const int mission = shmup::WantedStage() >= 0 ? shmup::WantedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (mission <= 0 || mission >= kMissions) {
            return false;
        }
        c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(mission);
        const uint8_t *joins = Program(kJoins + kJoinsSize * static_cast<uint32_t>(mission));
        for (int n = 0; n < kPlayers; n++) {
            SetRam8(Player(n) + kPow, joins[0]);
            SetRam32(Player(n) + kMoney, static_cast<uint32_t>(joins[2] << 8 | joins[3]) << 8);
            uint8_t level = 0;
            while (level < kTopLevel && Program(kPowOfLevel + level)[0] <= joins[0]) {
                level++;
            }
            SetRam8(Player(n) + kLevel, level);
        }
        return false;
    }

    // --- the cheats ---

    // "Infinite fuel": nothing hurts, and the fuel does not go down
    bool Unhurt() {
        return GameOn() && ((FeatureOn("infinite_fuel") && CheatsWork()) || shmup::Protected());
    }
    bool InterruptGoesOn(M68K &) {
        if (Unhurt()) {
            SetRam8(kUnhurt, 1);
        }
        return false;
    }

    // "Enemies fall in one hit": one that a shot has just hit has no more left than any shot takes
    void Weaken(uint32_t strength, uint16_t to) {
        if (FeatureOn("one_hit") && CheatsWork() && static_cast<int16_t>(Ram16(strength)) > to) {
            SetRam16(strength, to);
        }
    }
    uint32_t Object(uint32_t address) {
        return 0xFF0000 | (address & 0xFFFF);
    }
    bool Hit(M68K &c) {
        Weaken(Object(c.a[2]) + kStrength, 1);
        return false;
    }
    // (these fall when less than nothing is left)
    bool HitParts(M68K &c) {
        if ((c.d[0] & 0xFFFF) > (c.d[1] & 0xFFFF) / 2) {
            Weaken(Object(c.a[2]) + kPart1, 0);
        }
        return false;
    }
    bool HitPart2(M68K &c) {
        Weaken(Object(c.a[2]) + kStrength, 0);
        return false;
    }
    bool HitMany(M68K &) {
        Weaken(kManyStrength, 1);
        return false;
    }
    bool HitMissile(M68K &c) {
        Weaken(Object(c.a[6]) + kStrength, 1);
        return false;
    }

    // How many of the special weapon each player had left after the last frame
    uint16_t g_shots[kPlayers] = {};

    void Cheats() {
        const bool playing = GameOn() && Ram16(kPhase) == kPhaseMission;
        const bool hangar = GameOn() && Ram16(kPhase) != kPhaseMission && Ram16(kStep) == kHangarWeapons;
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t player = Player(n);
            const uint16_t left = Ram16(player + kShots);
            if (FeatureOn("infinite_weapons") && playing && Flies(n) && left < g_shots[n]) {
                SetRam16(player + kShots, g_shots[n]);
            }
            g_shots[n] = playing && Flies(n) ? Ram16(player + kShots) : 0;
            if (FeatureOn("full_power") && playing && Flies(n)) {
                SetRam8(player + kLevel, kTopLevel);
            }
            if (FeatureOn("full_purse") && hangar && Ram8(player + kPlays) == 2 && Ram32(player + kMoney) < kFullPurse) {
                SetRam32(player + kMoney, kFullPurse);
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
        ar.Mark(0x43415749); // CAWI
        ar.Pod(g_title);
        ar.Pod(g_shots);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin: the board's own free play.",
                             kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.",
                             0});
    game.features.push_back({"start_stage", "Game", "Start at mission",
                             "A new game starts at the mission chosen, with what a player who joins there is given.", 0, StageNames()});
    game.features.push_back({"infinite_fuel", "Cheats", "Infinite fuel", "Nothing takes the players' fuel: no hit, and no time."});
    game.features.push_back({"infinite_weapons", "Cheats", "Infinite special weapons", "The special weapon never runs out."});
    game.features.push_back({"full_power", "Cheats", "Full power", "Each plane's gun is always at its highest level."});
    game.features.push_back({"full_purse", "Cheats", "A full purse", "Each player always has $90,000 in the hangar."});
    game.features.push_back({"one_hit", "Cheats", "Enemies fall in one hit", "Any shot that hurts an enemy brings it down."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kGameBegins, "GameBegins", GameBegins);
    AddHook(kInterruptGoesOn, "InterruptGoesOn", InterruptGoesOn);
    AddHook(kHit, "Hit", Hit);
    AddHook(kHitParts, "HitParts", HitParts);
    AddHook(kHitPartsToo, "HitPartsToo", HitParts);
    AddHook(kHitPart2, "HitPart2", HitPart2);
    AddHook(kHitPart2Too, "HitPart2Too", HitPart2);
    AddHook(kHitMany, "HitMany", HitMany);
    AddHook(kHitMissile, "HitMissile", HitMissile);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
