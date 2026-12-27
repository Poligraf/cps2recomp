// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round: the game's own features (free play, a stage to start at, the cheats, how many play), and what
// it has of the toolkit's (title.cpp, modes.cpp, music.cpp).
#include "beat.h"
#include "four.h"
#include "game.h"
#include "knights.h"
#include "lift.h"
#include "machine.h"
#include "state.h"

#include <cstdint>

namespace cps2recomp {

bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void RegisterModes();
void TitleFrame(Machine &machine);
void TitleState(Archive &ar);
void RegisterTitle();
void RegisterMusic(Game &g);
void ViewerGameBegins();
void ModelGameBegins();

namespace {
    using namespace knights;

    // 0063B4: a game begins (its stage is 0). Begun at the stage chosen, or the viewer's; the knights' levels are made
    // the least the stage asks by the game itself (00B3B6, for one who joins there)
    bool OnGameBegins(M68K &) {
        if (Ram8(kMode) == kModeShow) {
            return false; // (a demonstration)
        }
        if (beat::ModelViewer()) {
            ModelGameBegins();
        }
        if (beat::Viewing()) {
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

    // How many play, and on how many coin slots: bank B, bit 6 a slot each, bit 7 three players. Four is the port's own
    // (four.cpp): three's switches, and a fourth.
    enum { kPlayersAsSet, kTwo, kThreeChutes, kThreeOneChute, kFourOneChute, kFourChutes };
    int PlayersChosen() {
        return ChoicesLeftOut() ? kPlayersAsSet : FeatureValue("board_player_mode");
    }

    void PlayersFrame(Machine &machine) {
        static constexpr uint8_t kSwitches[] = {0, 0x00, 0xC0, 0x80, 0x80, 0xC0}; // (by choice: the bits as they are set)
        const int players = PlayersChosen();
        SetFourPlayers(players >= kFourOneChute, !ChoicesLeftOut() && FeatureOn("board_two_per_knight"));
        if (players != kPlayersAsSet) {
            machine.dip[1] = static_cast<uint8_t>((machine.dip[1] & ~0xC0) | kSwitches[players]);
        }
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        PlayersFrame(machine);
        if (machine.testSwitch || ChoicesLeftOut()) {
            return;
        }
        // (the game reads its switches in every vertical blank, so a choice counts at once)
        if (FeatureOn("free_play")) {
            machine.dip[2] &= ~0x04;
        }
        if (Ram8(kMode) != kModePlay || Ram16(kStep) != kStepPlay) {
            return;
        }
        for (int n = 0; n < (four::g_four ? 4 : kPlayers); n++) {
            const uint32_t player = four::Record(n);
            if (Ram8(player + kInPlay) == 0) {
                continue;
            }
            // (one already down keeps to it: health is only filled while there is some)
            const uint16_t health = Ram16(player + kHealth), full = Ram16(player + kFullHealth);
            if (FeatureOn("infinite_health") && health > 0 && health < full) {
                SetRam16(player + kHealth, full);
            }
            if (FeatureOn("infinite_lives") && Ram8(player + kLives) == 0) {
                SetRam8(player + kLives, 1);
            }
        }
        if (FeatureOn("one_hit")) {
            for (int n = 0; n < kEnemyCount; n++) {
                const uint32_t enemy = kEnemies + static_cast<uint32_t>(n) * kEnemySize;
                const uint16_t health = Ram16(enemy + kHealth);
                if (Ram8(enemy + kInPlay) != 0 && health > 1 && health < 0x8000) {
                    SetRam16(enemy + kHealth, 1);
                }
            }
        }
        if (FeatureOn("infinite_time")) {
            SetRam8(kClockFrames, 0);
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
    g.coopPlayers = [] { return PlayersChosen() >= kFourOneChute ? 4 : PlayersChosen() == kTwo ? 2 : 3; }; // (as set: game.cfg's dip, three)
    g.features.push_back({"board_player_mode", "Board", "Players",
                          "How many can play at once, and whether they share one coin chute or have one each. A new board: three, "
                          "a chute each. Four is the port's own: the game was made for three. Takes effect after Reset.",
                          0, {"As the board is set", "Two, one chute", "Three, a chute each", "Three, one chute", "Four, one chute",
                              "Four, a chute each"}});
    g.features.push_back({"board_two_per_knight", "Board", "Two players per knight",
                          "Two players can be the same knight, the second in colours of his own; if more pick him, the Lady of the Lake "
                          "decides which two. The port's own. Always so with four players. Takes effect with the next game.",
                          0});
    g.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    RegisterTitle();
    g.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                          {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7"}});
    g.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    g.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A player who goes down always has another life."});
    g.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still."});
    g.features.push_back({"one_hit", "Cheats", "Enemies fall in one hit", "Any blow that lands puts an enemy down."});

    AddHook(kGameBegins, "OnGameBegins", OnGameBegins);
    four::RegisterPlay();
    four::RegisterTargets();
    four::RegisterColours();
    four::RegisterScreen();
    four::RegisterTally();
    RegisterModes();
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
