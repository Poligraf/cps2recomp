// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons: the game's own features (free play, a stage to start at, the cheats), and what it has of the
// toolkit's (title.cpp, modes.cpp, viewer.cpp, music.cpp).
#include "beat.h"
#include "four.h"
#include "game.h"
#include "kod.h"
#include "lift.h"
#include "machine.h"
#include "state.h"

#include <algorithm>
#include <cstdint>

namespace cps2recomp {

bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void RegisterModes();
void TitleFrame(Machine &machine);
void RegisterTitle();
void RegisterMusic(Game &g);
void ViewerGameBegins();
void SetFourPlayers(bool four); // four.cpp

namespace {
    using namespace kod;

    constexpr uint32_t kBootFrames = 120; // (the board's start, before the show works out the switches)

    // 004376: a game begins (its stage is 0). Begun at the stage chosen, or the viewer's
    bool OnGameBegins(M68K &) {
        if (beat::StageViewer()) {
            ViewerGameBegins();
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

    // How many play, and on how many coin slots: bank A, bit 3 a slot each, bit 4 three players (by the Players choice:
    // As the board is set, Two one chute, Three a chute each, Three one chute, Four one chute, Four a chute each). Four
    // is the port's own (four.cpp): three's switches, and a fourth.
    enum { kPlayersAsSet, kTwo, kThreeChutes, kThreeOneChute, kFourOneChute, kFourChutes };
    void PlayersFrame(Machine &machine) {
        const int players = ChoicesLeftOut() ? kPlayersAsSet : FeatureValue("board_player_mode");
        SetFourPlayers(players >= kFourOneChute);
        if (players == kPlayersAsSet) {
            return;
        }
        static constexpr uint8_t kSwitches[] = {0, 0x00, 0x18, 0x10, 0x10, 0x18}; // (by choice: the bits as they are set)
        machine.dip[0] = static_cast<uint8_t>((machine.dip[0] & ~0x18) | kSwitches[players]);
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        PlayersFrame(machine);
        if (machine.testSwitch || ChoicesLeftOut()) {
            return;
        }
        if (FeatureOn("free_play")) {
            machine.dip[2] &= ~0x04;
        }
        // (the board works out its free play from the switch only as its show starts: put in what the switch now
        // says, so that a choice made later counts at once)
        if (machine.frame > kBootFrames) {
            for (int n = 0; n < kPlayers; n++) {
                SetRam8(Slot(n) + kFreePlay, (machine.dip[2] & 0x04) ? 0 : 4);
            }
        }
        if (Ram8(kInGame) == 0 || Ram8(kStep) != kStepPlay) {
            return;
        }
        for (int n = 0; n < (four::g_four ? 4 : kPlayers); n++) {
            const uint32_t player = Player(n);
            if (Ram8(player + kInPlay) == 0) {
                continue;
            }
            if (FeatureOn("infinite_health")) {
                SetRam16(player + kHealth, Ram16(player + kFullHealth));
            }
            if (FeatureOn("infinite_lives")) {
                const uint8_t least = static_cast<uint8_t>(std::max<uint16_t>(Ram16(kExtraLives), 1));
                if (Ram8(player + kLives) < least) {
                    SetRam8(player + kLives, least);
                }
            }
        }
        if (FeatureOn("infinite_time")) {
            SetRam16(kClockFrames, kClockTick);
        }
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        TitleFrame(machine);
    }
} // namespace

void RegisterGame() {
    Game &g = TheGame();
    // Players in the match, on the host's Online page: as many as this game's sources say (Game::coopMost), up to what the
    // Board page's Players seats; two unless chosen. Two at one machine (People at this machine) sit side by side.
    g.coopMost = 4;
    g.coopPlayers = [] {
        const int mode = ChoicesLeftOut() ? kPlayersAsSet : FeatureValue("board_player_mode");
        return mode >= kFourOneChute ? 4 : mode == kTwo ? 2 : 3; // (as set: game.cfg's dip, three)
    };
    g.features.push_back({"board_player_mode", "Board", "Players",
                          "How many can play at once, and whether they share one coin chute or have one each. A new board: three, "
                          "a chute each. Four is the port's own: the game was made for three. Takes effect after Reset.",
                          0, {"As the board is set", "Two, one chute", "Three, a chute each", "Three, one chute", "Four, one chute",
                              "Four, a chute each"}});
    g.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    RegisterTitle();
    g.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                          {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8", "Stage 9",
                           "Stage 10", "Stage 11", "Stage 12", "Stage 13", "Stage 14", "Stage 15", "Stage 16"}});
    g.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    g.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A player who goes down always has another life."});
    g.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still."});

    AddHook(kGameBegins, "OnGameBegins", OnGameBegins);
    four::RegisterPlay();
    four::RegisterCounts();
    four::RegisterTargets();
    four::RegisterBlows();
    four::RegisterToken();
    four::RegisterStages();
    four::RegisterRest();
    four::RegisterPanels();
    RegisterModes();
    RegisterMusic(g);

    g.beforeFrame = BeforeFrame;
    g.frame = Frame;
    g.state = [](Archive &ar) { ModesState(ar); };
    OwnFeatures({"start_stage"});
}

} // namespace cps2recomp
