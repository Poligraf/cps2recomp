// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round: the Alternative modes (beat/beat.h): attract mode, all of it or some of its parts, score attack
// and the stage and model viewers (viewer.cpp, model.cpp).
#include "beat.h"
#include "knights.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp {

namespace {
    using namespace knights;

    enum { kShowAll, kShowTitles, kShowStories, kShowKnights, kShowLessons, kShowDemonstrations, kShowRankings };
    constexpr uint32_t kBootFrames = 740; // (the warning's end: the show's first part begins at frame 735)

    bool Wanted(uint16_t part, int show) {
        switch (show) {
        case kShowTitles: return part == kShowTitle;
        case kShowStories: return part == kShowStory;
        case kShowKnights: return part == kShowKnight;
        case kShowLessons: return part == kShowLesson;
        case kShowDemonstrations: return part == kShowDemo;
        default: return part == kShowRanking;
        }
    }

    // 00F6B4: the show is about to run its part. Attract mode with only some of them: one not wanted is passed before it
    // has set anything up. The ranking's end turns to the next knight (01E75A), so passing it does too.
    bool ShowRuns(M68K &) {
        const int show = beat::AttractShow();
        if (!beat::AttractMode() || beat::Starting() || show == kShowAll || Ram16(kShowStep) != 0) {
            return false;
        }
        uint16_t part = Ram16(kShow);
        for (int n = 0; part != kShowStarts && n < 8 && !Wanted(part, show); n++) {
            if (part >= kShowRanking) {
                part = kShowSword;
                SetRam8(kShowRound, static_cast<uint8_t>((Ram8(kShowRound) + 1) % 3));
            } else {
                part = static_cast<uint16_t>(part + 2);
            }
        }
        SetRam16(kShow, part);
        return false;
    }

    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }

    bool ShowBegun(const Machine &machine) {
        return machine.frame > kBootFrames && Ram16(kShow) != kShowStarts;
    }
} // namespace

bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    if (beat::AttractMode()) {
        machine.dip[2] &= ~0x20; // (the demonstrations' sound on)
    }
    if (beat::ScoreAttack()) {
        machine.dip[2] |= 0x44; // (no continue, no free play)
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ViewerState(Archive &ar); // viewer.cpp
void ModelState(Archive &ar);  // model.cpp

void ModesState(Archive &ar) {
    beat::State(ar);
    ViewerState(ar);
    ModelState(ar);
}

void DescribeViewer(beat::Description &d); // viewer.cpp
void DescribeModel(beat::Description &d);  // model.cpp
void RegisterModelLevel();

void RegisterModes() {
    beat::Description d;
    DescribeViewer(d);
    DescribeModel(d);
    d.shows = {"The title only", "The story only", "The knights only", "How to play only", "The demonstrations only",
               "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the title, only the story, only the three "
                   "knights, only how to play, only the demonstration fights, or only the ranking, over and over.";
    d.showBegun = ShowBegun;
    d.canStart = ShowBegun;
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = [] { return Ram8(kMode) == kModePlay || Ram8(kMode) == kModeSelect; };
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    beat::Register(d);
    RegisterModelLevel();
    AddHook(kShowRuns, "ShowRuns", ShowRuns);
}

} // namespace cps2recomp
