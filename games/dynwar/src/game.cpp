// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dynasty Wars: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a stage, the cheats, the
// modes (modes.cpp, model.cpp) and the music's names (music.cpp). Free play and the board's other settings are DIP switches, in
// game.cfg.
#include "beat.h"
#include "dynwar.h"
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
void StrikeTested(uint32_t strike, uint32_t target, int strikeX, uint32_t strikeReach, uint32_t targetReach);
std::vector<const char *> StageNames();

namespace {
    using namespace dynwar;

    bool Cheat(const char *name) {
        return Ram8(kGameTask) != 0 && FeatureOn(name) && !ChoicesLeftOut();
    }
    uint32_t InRam(uint32_t address) {
        return 0xFF0000 | (address & 0xFFFF);
    }
    uint16_t Word(uint32_t at) {
        return static_cast<uint16_t>(Program(at)[0] << 8 | Program(at)[1]);
    }
    bool IsPlayer(uint32_t object) {
        return object == kPlayers || object == kPlayers + kPlayerSize;
    }
    uint16_t MostMen(uint32_t player) {
        return Word(kMostMen + 8u * (Ram8(player + kWho) & 6) + 2u * std::min(Ram8(player + kLevel), kTopLevel));
    }

    // --- start at a stage ---

    // The stage a new game begins at, from 0
    int StartStage() {
        if (beat::Viewing()) {
            return beat::ViewedStage();
        }
        return ChoicesLeftOut() ? 0 : std::clamp(FeatureValue("start_stage"), 0, kStages - 1);
    }
    // The map before a stage: a game that has just begun has it for the stage chosen, and each player what one who joins there is given
    // (0414D8)
    bool MapBegins(M68K &) {
        if (beat::ModelViewer() && beat::ViewedCharacter() < 4) {
            SetRam8(kPlayers + kWho, static_cast<uint8_t>(2 * beat::ViewedCharacter())); // (the first four are the heroes)
        }
        const int stage = Ram8(kGameTask) != 0 && Ram8(kStage) == 0 ? StartStage() : 0;
        if (stage == 0) {
            return false;
        }
        SetRam8(kStage, static_cast<uint8_t>(stage));
        for (uint32_t n = 0; n < 2; n++) {
            const uint32_t player = kPlayers + n * kPlayerSize;
            if ((Ram8(kWhoPlays) >> n & 1) == 0) {
                continue;
            }
            SetRam8(player + kLevel, static_cast<uint8_t>(stage));
            SetRam8(player + kArms, static_cast<uint8_t>(stage));
            SetRam16(player + kSkill, Word(kSkillNeeded + 2u * static_cast<uint32_t>(stage - 1)));
            SetRam16(player + kMen, MostMen(player));
            SetRam16(player + kMenShown, MostMen(player));
        }
        return false;
    }

    // --- the cheats ---

    // A strike that takes a player's last man leaves one, and then...
    bool LastMan(M68K &c) {
        const uint32_t player = InRam(c.a[0]);
        if (!IsPlayer(player) || !(Cheat("infinite_health") || beat::Viewing())) {
            return false;
        }
        SetRam16(player + kMen, 1);
        SetRam8(player + kThere, 2);
        c.pc = kLastManDone;
        return true;
    }
    // ...they are all back when they are counted
    bool MenWritten(M68K &c) {
        const uint32_t player = InRam(c.a[6]);
        if (IsPlayer(player) && Ram16(player + kMen) != 0 && (Cheat("infinite_health") || beat::Viewing())) {
            SetRam16(player + kMen, MostMen(player));
            SetRam16(player + kMenShown, MostMen(player));
        }
        return false;
    }
    // Tactics that cost no men: the rest of what this does
    bool Tactics(M68K &c) {
        if (!Cheat("free_tactics")) {
            return false;
        }
        SetRam8(kStillA, 0x60);
        SetRam16(kStillB, 0x20);
        Return(c);
        return true;
    }
    // "One-hit knockouts": a player's strike has the strength for it
    bool PlayersStrike(M68K &c) {
        const uint32_t strike = InRam(c.a[0]);
        if (Cheat("one_hit") && Ram16(strike + kStrength) != 0) {
            SetRam16(strike + kStrength, 0x7FFF);
        }
        StrikeTested(strike, InRam(c.a[1]), static_cast<int16_t>(c.d[5]), c.a[2], c.a[3]);
        return false;
    }

    void Cheats() {
        if (Ram8(kGameTask) == 0 || Ram16(kStep) != kStepPlay) {
            return;
        }
        if (Cheat("infinite_time") || beat::Viewing()) {
            SetRam16(kWaited, 0);
            SetRam8(kTiring, 0);
        }
        for (uint32_t n = 0; n < 2 && Cheat("full_power"); n++) {
            const uint32_t player = kPlayers + n * kPlayerSize;
            if (Ram8(player + kThere) != 0) {
                SetRam8(player + kLevel, kTopLevel);
                SetRam8(player + kArms, kTopLevel);
            }
        }
    }

    // --- "Straight to the title": the board's start, its ranking and its story run unseen ---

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
            if (g_title.skipping &&
                (machine.frame > kTitleFrame || (machine.frame > kBootFrames && Ram8(kGameTask) != 0) || machine.testSwitch)) {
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
        ar.Mark(0x44594E57); // DYNW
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
    game.features.push_back({"start_stage", "Game", "Start at stage",
                             "A new game starts at the stage chosen, with the level and the arms a player who joins there is given.", 0,
                             StageNames()});
    game.features.push_back({"infinite_health", "Cheats", "Infinite men", "The men a hit takes come back at once."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The men do not tire of waiting."});
    game.features.push_back({"free_tactics", "Cheats", "Free tactics", "Tactics cost no men."});
    game.features.push_back({"full_power", "Cheats", "Full power", "The highest level, with the strongest arms."});
    game.features.push_back({"one_hit", "Cheats", "One-hit knockouts", "A strike beats most enemies."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kMapBegins, "MapBegins", MapBegins);
    AddHook(kLastMan, "LastMan", LastMan);
    AddHook(kMenWritten, "MenWritten", MenWritten);
    AddHook(kTactics, "Tactics", Tactics);
    AddHook(kAgainstSoldier, "AgainstSoldier", PlayersStrike);
    AddHook(kAgainstRider, "AgainstRider", PlayersStrike);
    AddHook(kAgainstGeneral, "AgainstGeneral", PlayersStrike);
    AddHook(kAgainstThing, "AgainstThing", PlayersStrike);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
