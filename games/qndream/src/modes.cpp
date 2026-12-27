// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz Nanairo Dreams: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
#include "beat.h"
#include "qndream.h"
#include "state.h"

#include <cstdint>
#include <vector>

namespace cps2recomp {

void MarkRightAnswer(std::vector<HudBox> &boxes); // game.cpp

namespace {
    using namespace qndream;

    // The show's part turns to one not wanted: to the one that is, before it has set anything up
    bool ShowTurn(M68K &) {
        constexpr uint16_t kParts[] = {0, kPartStory, kPartTitle, kPartHowTo, kPartRanking};
        const int show = beat::AttractMode() ? beat::AttractShow() : 0;
        if (show > 0 && Ram16(kShowStep) == 0 && Ram16(kShowPart) != kParts[show]) {
            SetRam16(kShowPart, kParts[show]);
        }
        return false;
    }

    // --- the boards' viewer: a game begun unseen goes to the month's board (its story left out), and waits there ---

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        machine.players[0] = !GameOn() && (frames & 0xC) == 0 ? kStart : 0;
        if (GameOn() && Ram16(kGameStep) == kStepStory && Ram8(kFading) == 0) {
            SetRam16(kGameStep, kStepBoard);
            SetRam16(kGamePart, 0);
            SetRam16(kBoardPart, 0);
            SetRam16(kBoardPartStep, 0);
        }
        return GameOn() && Ram16(kGameStep) == kStepBoard && Ram16(kBoardPart) == kPlayersTurn;
    }
    void View(Machine &, int, int x, int y) {
        constexpr uint16_t kLong = 60;
        SetRam16(kTurnTime, kLong);
        if (x < 0) {
            return;
        }
        const uint16_t across = static_cast<uint16_t>(x), down = static_cast<uint16_t>(y);
        SetRam16(kMapAcross, across);
        SetRam16(kMapDown, down);
        for (const uint32_t place : {kMapKept, kMapShown}) {
            SetRam16(place, across);
            SetRam16(place + 2, down);
        }
    }
} // namespace

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}
int ViewedMonth() { // (-1: none)
    return beat::Viewing() ? beat::ViewedStage() : -1;
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ModesState(Archive &ar) {
    beat::State(ar);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The story only", "The title only", "How to play only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only one of its parts, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames && (beat::AttractShow() == 0 || Ram16(kShowPart) != 0); };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && !GameOn(); };
    d.credit = [] {}; // (the board's free play is on for it)
    d.credits = [] { return GameOn() ? 0 : 1; };
    d.inGame = GameOn;
    d.score = [] { return Ram32(Player(0) + kScore); };
    d.stages = {"April", "May", "June", "July", "August", "September"};
    d.toStage = ToStage;
    d.stagePath = [](int month, std::vector<beat::Description::Place> &path) {
        const int top = month == kJuly ? kMapDownJuly : 0;
        path = {{kMapAcrossLeast, top}, {kMapAcrossMost, top}, {kMapAcrossMost, kMapDownMost}, {kMapAcrossLeast, kMapDownMost}};
    };
    d.stageCamera = [](int &x, int &y) {
        x = S16(kMapAcross);
        y = S16(kMapDown);
    };
    d.view = View;
    d.drawnBoxes = MarkRightAnswer;
    beat::Register(d);
    AddHook(kShowTurn, "ShowTurn", ShowTurn);
}

} // namespace cps2recomp
