// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Twins: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a round, the cheats, the
// modes (modes.cpp, model.cpp) and the music's names (music.cpp). Free play and the board's other settings are DIP switches, in
// game.cfg.
#include "beat.h"
#include "mtwins.h"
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
void SwordTested(uint32_t sword);
std::vector<const char *> RoundNames();

namespace {
    using namespace mtwins;

    bool Cheat(const char *name) {
        return Ram8(kGameOn) != 0 && FeatureOn(name) && !ChoicesLeftOut();
    }

    // --- start at a round ---

    // The round a new game begins at (0: the players' choice of the first three, as the board has it)
    int StartRound() {
        if (Ram8(kGameOn) == 0) {
            return 0;
        }
        if (beat::Viewing()) {
            return beat::ViewedStage() + 1;
        }
        return ChoicesLeftOut() ? 0 : std::clamp(FeatureValue("start_round"), 0, kRounds);
    }

    // What a player who joins the game at a round is given, by the game's own tables
    void Give(uint32_t player, int round) {
        const uint32_t place = static_cast<uint32_t>(round - 1);
        const uint8_t level = Program(kLevelGiven + place)[0];
        const uint32_t vitality = (Ram8(kManyLives) != 0 ? kVitalities : kVitalitiesOneLife) + 2u * level;
        const uint16_t most = static_cast<uint16_t>(Program(vitality)[0] << 8 | Program(vitality)[1]);
        SetRam8(player + kLevel, level);
        SetRam16(player + kVitality, most);
        SetRam16(player + kVitalityMost, most);
        SetRam8(player + kMagic, Program(kMagicGiven + place)[0]);
        SetRam8(player + kMagicLeft, std::max(Ram8(player + kMagicLeft), Program(kMagicsGiven + place)[0]));
    }

    // A round after the first three: they are done, and the one before it was the last
    bool NextRound(M68K &) {
        const int round = StartRound();
        if (round > kChosenRounds && Ram8(kRoundsDone) == 0) {
            SetRam8(kRoundsDone, kFirstThreeDone);
            SetRam8(kRound, static_cast<uint8_t>(round - 1));
            for (uint32_t n = 0; n < 2; n++) {
                if (Ram8(kPlayers + n * kPlayerSize + kThere) != 0) {
                    Give(kPlayers + n * kPlayerSize, round);
                }
            }
        }
        return false;
    }
    // One of the first three: chosen, as when one alone is left
    bool RoundChoice(M68K &c) {
        const int round = StartRound();
        if (round == 0 || round > kChosenRounds || Ram8(kRoundsDone) != 0) {
            return false;
        }
        c.d[4] = (c.d[4] & 0xFFFF0000u) | static_cast<uint32_t>(4 * (round - 1));
        c.pc = kRoundChosen;
        return true;
    }

    // --- the cheats ---

    bool LifeLost(M68K &c) {
        if (Cheat("infinite_lives")) {
            const uint32_t player = 0xFF0000 | (c.a[0] & 0xFFFF);
            SetRam8(player + kLives, static_cast<uint8_t>(Ram8(player + kLives) + 1));
        }
        return false;
    }
    bool MagicUsed(M68K &c) {
        if (Cheat("infinite_magic")) {
            const uint32_t player = 0xFF0000 | (c.a[0] & 0xFFFF);
            SetRam8(player + kMagicLeft, static_cast<uint8_t>(Ram8(player + kMagicLeft) + 1));
        }
        return false;
    }
    // "One-hit knockouts": a sword that strikes has the strength for it
    bool AgainstSword(M68K &c) {
        const uint32_t sword = 0xFF0000 | (c.a[2] & 0xFFFF);
        if (Cheat("one_hit") && Ram8(sword + kThere) != 0 && Ram16(sword + kStrength) != 0) {
            SetRam16(sword + kStrength, 0x7FFF);
        }
        SwordTested(sword);
        return false;
    }

    void Cheats() {
        if (Ram8(kGameOn) == 0 || Ram8(kStep) != kStepPlay) {
            return;
        }
        for (uint32_t n = 0; n < 2; n++) {
            const uint32_t player = kPlayers + n * kPlayerSize;
            if (Ram8(player + kThere) == 0) {
                continue;
            }
            if (Cheat("full_power")) {
                SetRam8(player + kLevel, kTopLevel);
                const uint32_t most = (Ram8(kManyLives) != 0 ? kVitalities : kVitalitiesOneLife) + 2u * kTopLevel;
                SetRam16(player + kVitalityMost, static_cast<uint16_t>(Program(most)[0] << 8 | Program(most)[1]));
            }
            if ((Cheat("infinite_health") || beat::Viewing()) && Ram16(player + kVitality) != 0) {
                SetRam16(player + kVitality, Ram16(player + kVitalityMost));
            }
        }
        if (Cheat("infinite_time") || beat::Viewing()) {
            SetRam16(kTimeFrames, 60);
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
        ar.Mark(0x4D545749); // MTWI
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin: the board's own free play.",
                             kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
    std::vector<const char *> rounds = RoundNames();
    rounds.insert(rounds.begin(), "As the board has it");
    game.features.push_back({"start_round", "Game", "Start at round",
                             "A new game starts at the round chosen, with what a player who joins there is given, in place of the board's "
                             "choice of the first three.",
                             0, rounds});
    game.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "No player loses a life."});
    game.features.push_back({"infinite_health", "Cheats", "Infinite vitality", "What a hit takes comes back at once."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The round's clock stands still."});
    game.features.push_back({"infinite_magic", "Cheats", "Infinite magic", "Magic is not used up."});
    game.features.push_back({"full_power", "Cheats", "Full power", "The sword is always the strongest, and the most vitality the highest."});
    game.features.push_back({"one_hit", "Cheats", "One-hit knockouts", "A blow of the sword beats most enemies."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kNextRound, "NextRound", NextRound);
    AddHook(kRoundChoice, "RoundChoice", RoundChoice);
    AddHook(kLifeLost, "LifeLost", LifeLost);
    AddHook(kMagicUsed, "MagicUsed", MagicUsed);
    AddHook(kAgainstSword, "AgainstSword", AgainstSword);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
