// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs: the game's own features (free play, the cheats), and what it has of the toolkit's (title.cpp, modes.cpp,
// music.cpp).
#include "beat.h"
#include "four.h"
#include "game.h"
#include "lift.h"
#include "machine.h"
#include "mercs.h"
#include "state.h"

#include <cstdint>

namespace cps2recomp {

bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void RegisterModes();
void SetFourPlayers(bool four); // four.cpp
void TitleFrame(Machine &machine);
void TitleState(Archive &ar);
void RegisterTitle();
void RegisterMusic(Game &g);
bool ViewerClockStill(); // viewer.cpp

namespace {
    using namespace mercs;

    constexpr uint32_t kBootFrames = 240; // (the board's start: its settings are worked out by frame 200)

    // How many play, and on how many coin slots (bank B: bit 3 three slots, bit 4 three players), by the Players choice:
    // As the board is set, Two one slot, Three one slot, Three a slot each, Four one slot, Four a slot each. (Two on
    // three slots is not a setting: the board stops at an error.) Four is the port's own (four.cpp): three's switches,
    // and a fourth.
    enum { kPlayersAsSet, kTwo, kThreeOneSlot, kThreeSlots, kFourOneSlot, kFourSlots };
    void PlayersFrame(Machine &machine) {
        const int players = ChoicesLeftOut() ? kPlayersAsSet : FeatureValue("board_player_mode");
        SetFourPlayers(players >= kFourOneSlot);
        if (players == kPlayersAsSet) {
            return;
        }
        static constexpr uint8_t kSwitches[] = {0, 0x00, 0x10, 0x18, 0x10, 0x18};
        machine.dip[1] = static_cast<uint8_t>((machine.dip[1] & ~0x18) | kSwitches[players]);
    }

    // Free play. The board has none: a player who presses Start with no credit is given one, which the board takes
    // for Start as it does a coin's (with one slot, every player's credit is player 1's)
    void FreePlay(Machine &machine) {
        if (!FeatureOn("free_play") || machine.frame < kBootFrames) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            if (!(machine.players[n] & kStart)) {
                continue;
            }
            const uint32_t credits = Credits(Ram8(kOneSlot) != 0 ? 0 : n);
            if (Ram8(credits) == 0) {
                SetRam8(credits, 1);
            }
        }
        if (four::g_four && (machine.players[3] & kStart) && Ram8(four::SlotOf4() + 7) == 0) {
            SetRam8(four::SlotOf4() + 7, 1);
        }
    }

    // 0059DC: a hit is about to come off a record's health (d0 from it): a player's, with infinite health or in the
    // viewers, is spared
    bool Damage(M68K &c) {
        const bool viewing = beat::Viewing() && !beat::Starting();
        if (!viewing && (ChoicesLeftOut() || !FeatureOn("infinite_health"))) {
            return false;
        }
        const uint32_t record = c.a[1] & 0xFFFFFF;
        for (int n = 0; n < kPlayers; n++) {
            if (record == Player(n)) {
                c.d[0] &= ~0xFFu;
                return false;
            }
        }
        if (four::IsFourth(record)) {
            c.d[0] &= ~0xFFu;
        }
        return false;
    }

    // 0020E4: a game has just been set to begin, its stage cleared: the stage chosen put in (the viewer's, or Start at
    // mission's)
    bool GameBegins(M68K &) {
        four::NewGame4();
        if (beat::Viewing()) {
            SetRam8(kStage, static_cast<uint8_t>(beat::ViewedStage())); // (the viewer's)
            return false;
        }
        if (ChoicesLeftOut()) {
            return false;
        }
        const int stage = FeatureValue("start_stage");
        if (stage > 0 && stage < kStages) {
            SetRam8(kStage, static_cast<uint8_t>(stage));
        }
        return false;
    }

    // 003A40: the clock is about to be counted down a second: with infinite time (or in the viewers), it is not
    bool ClockCount(M68K &c) {
        if (!ViewerClockStill() && (ChoicesLeftOut() || !FeatureOn("infinite_time"))) {
            return false;
        }
        c.pc = kClockCounted;
        return true;
    }

    void Cheats() {
        for (int n = 0; n < kPlayers + 1; n++) {
            const bool fourth = n == kPlayers;
            if (fourth ? !four::g_four || Ram8(four::kState4) != kStatePlaying : Ram8(kPlayerState + n) != kStatePlaying) {
                continue;
            }
            const uint32_t player = fourth ? four::kFourth : Player(n);
            if (FeatureOn("infinite_health") && Ram8(player + kHealth) < Ram8(player + kHealthMost)) {
                SetRam8(player + kHealth, Ram8(player + kHealthMost));
            }
            if (FeatureOn("infinite_mega_crash") && Ram8(player + kMegaCrash) == 0) {
                SetRam8(player + kMegaCrash, 1);
            }
        }
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        PlayersFrame(machine);
        if (machine.testSwitch || ChoicesLeftOut()) {
            return;
        }
        FreePlay(machine);
        Cheats();
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        TitleFrame(machine);
        four::Colours();
    }
} // namespace

void RegisterGame() {
    Game &g = TheGame();
    g.vertical = true; // (the monitor stood on end: the port shows the picture upright)
    // Players in the match, on the host's Online page: as many as the Board page's Players seats (as set: three)
    g.coopMost = 4;
    g.coopPlayers = [] {
        const int mode = ChoicesLeftOut() ? kPlayersAsSet : FeatureValue("board_player_mode");
        return mode >= kFourOneSlot ? 4 : mode == kTwo ? 2 : 3;
    };
    g.features.push_back({"board_player_mode", "Board", "Players",
                          "How many can play at once, and whether they share one coin slot or have one each. A new board: "
                          "three, a slot each. Four is the port's own: a fourth Merc, in green. Takes effect after Reset.",
                          0, {"As the board is set", "Two, one slot", "Three, one slot", "Three, a slot each", "Four, one slot", "Four, a slot each"}});
    g.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board has no free play: Start gives a credit).",
                          kFeatureEnhanced});
    RegisterTitle();
    g.features.push_back({"start_stage", "Game", "Start at mission", "A new game starts at the beginning of the mission chosen.", 0,
                          {"Mission 1", "Mission 2", "Mission 3", "Mission 4", "Mission 5", "Mission 6", "Mission 7"}});
    g.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    g.features.push_back({"infinite_mega_crash", "Cheats", "Infinite Mega Crash", "A player always has a Mega Crash left."});
    g.features.push_back({"infinite_time", "Cheats", "Infinite time", "The mission's clock stands still."});

    AddHook(kDamage, "Damage", Damage);
    AddHook(kGameBegins, "GameBegins", GameBegins);
    AddHook(kClockCount, "ClockCount", ClockCount);
    RegisterModes();
    four::RegisterPlay();
    four::RegisterTargets();
    four::RegisterOwn();
    four::RegisterOver();
    four::RegisterMission();
    four::RegisterWorld();
    four::RegisterRank();
    four::RegisterSeat();
    four::RegisterIntro();
    RegisterMusic(g);

    g.beforeFrame = BeforeFrame;
    g.frame = Frame;
    g.state = [](Archive &ar) {
        ModesState(ar);
        TitleState(ar);
    };
    OwnFeatures({"start_stage"});
}

} // namespace cps2recomp
