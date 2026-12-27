// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pnickies: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game. The model viewer is in model.cpp.
//
// Score attack and the viewers get into a game the way a player does: Start (free play is on for them), and the mode is chosen for them.
// In a viewer nothing has its turn once the game is there: the bottles stay empty.
#include "beat.h"
#include "pnickies.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);

namespace {
    using namespace pnickies;

    // --- attract mode: its parts that are not wanted are passed ---

    bool ShowTurn(M68K &) {
        const int wanted = beat::AttractMode() && !GameOn() ? beat::AttractShow() : 0;
        const uint16_t part = static_cast<uint16_t>(kPartSize * std::max(wanted - 1, 0));
        // (a part begins: another one's turn is this one's, one player's and two players' by turns)
        if (wanted > 0 && Ram16(kShowStep) == 0 && Ram16(kShowPart) != part) {
            SetRam16(kShowPart, part);
            SetRam8(kShowOfTwo, Ram8(kShowOfTwo) ^ 1);
        }
        return false;
    }

    // --- a game's mode, chosen for score attack and the viewers ---

    enum : int { kAlone, kAgainst, kSideBySide };
    constexpr int kPairs = static_cast<int>(std::size(kPictureLevels)); // (the viewer's stages: these, then the pair of versus)
    int ModeWanted() {
        return !beat::Viewing() ? kAlone : beat::ViewedStage() >= kPairs ? kAgainst : kSideBySide;
    }
    bool ModeChoice(M68K &c) {
        if (!beat::ScoreAttack() && !beat::Viewing()) {
            return false;
        }
        // (as the game does when it is chosen with player 1's button)
        const int mode = ModeWanted();
        SetRam8(c.a[6], static_cast<uint8_t>(mode));
        constexpr uint8_t kComesIn = 8;
        for (uint32_t n = 0; n <= (mode == kAlone ? 0u : 1u); n++) {
            SetRam8(Player(n), 1);
            SetRam8(kDoing + kDoingSize * n + kDoes, kComesIn);
        }
        SetRam8(kPlayersIn, mode == kAlone ? 1 : 3);
        c.pc = kModeChosen;
        return true;
    }

    // --- the viewers ---

    bool Played() {
        return GameOn() && Ram16(kGameStep) == kStepPlayed && Ram8(kDoing + kDoes) == kPlays;
    }
    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        machine.players[0] = !GameOn() && (frames & 0xC) == 0 ? kStart : 0;
        if (!Played() || Ram8(kFading) != 0 || Ram8(kLevelRecord + kLevelBefore) != Ram8(kLevelRecord + kLevel)) {
            return false;
        }
        for (uint32_t n = 0; n < kBehindCount; n++) {
            const uint32_t thing = kBehind + kBehindSize * n;
            if (Ram8(thing) != 0 && Ram8(thing + kBehindWhat) == kPicturesChange) {
                return false;
            }
        }
        return true;
    }
    bool PlayersTurn(M68K &c) {
        if (!beat::Viewing() || !Played()) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}
int ViewedPictures() {
    return beat::Viewing() && beat::ViewedStage() < kPairs ? std::max(beat::ViewedStage(), 0) : -1;
}
// The modes begin a game with no coin
bool FreeStart() {
    return beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    // (the board's switches: C's bit 5 off is the show's sound)
    if (beat::AttractMode()) {
        machine.dip[2] &= static_cast<uint8_t>(~0x20);
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The title only", "How to play only", "The two modes only", "The demonstrations only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only one of its parts, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && !GameOn(); };
    d.credit = [] {};
    d.credits = [] { return GameOn() ? 0 : 1; };
    d.inGame = GameOn;
    d.score = [] { // (kept in decimal digits)
        uint32_t score = 0;
        for (int digit = 7; digit >= 0; digit--) {
            score = 10 * score + (Ram32(Player(0) + kScore) >> (4 * digit) & 0xF);
        }
        return score;
    };
    d.stages = {"Levels 1 to 9", "Levels 10 to 29", "Levels 30 to 49", "From level 50 on", "Against each other"};
    d.toStage = ToStage;
    d.stagePath = [](int, std::vector<beat::Description::Place> &path) { path = {{0, 0}}; }; // (one screen)
    d.stageCamera = [](int &x, int &y) { x = y = 0; };
    d.view = [](Machine &, int, int, int) {};
    d.viewLayers = 0xD; // (not the first scroll screen: the words)
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowTurn, "ShowTurn", ShowTurn);
    AddHook(kModeChoice, "ModeChoice", ModeChoice);
    AddHook(kPlayersTurn, "PlayersTurn", PlayersTurn);
}

} // namespace cps2recomp
