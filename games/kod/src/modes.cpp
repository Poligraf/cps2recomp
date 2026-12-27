// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons: the menu's "Alternative modes" (beat/beat.h): attract mode, all of the show or only some of its
// parts, and score attack.
#include "beat.h"
#include "kod.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp {

namespace {
    using namespace kod;

    enum { kShowAll, kShowTitles, kShowDemonstrations, kShowStories, kShowRankings };
    constexpr uint32_t kBootFrames = 560; // (the warning's end: the show has begun by frame 580)

    bool Wanted(uint8_t part, int show) {
        // (the show goes round its parts three times, each a demonstration on another stage)
        const uint8_t kind = part == 0x00 || part == 0x0A || part == 0x16 ? kShowTitle
                             : part == 0x02 || part == 0x0C || part == 0x18 ? kShowDemo
                             : part == 0x08 || part == 0x12 || part == 0x1C ? kShowRanking
                             : part == kShowNotice ? kShowNotice
                                                   : kShowStory;
        switch (show) {
        case kShowTitles: return kind == kShowTitle;
        case kShowDemonstrations: return kind == kShowDemo;
        case kShowStories: return kind == kShowStory;
        default: return kind == kShowRanking;
        }
    }

    // 0029BA: the show is about to run its part. Attract mode with only some of them: one not wanted is passed before it
    // has set anything up (the notice, 14, is the Japanese board's)
    bool ShowRuns(M68K &) {
        const int show = beat::AttractShow();
        if (!beat::AttractMode() || beat::Starting() || show == kShowAll || Ram8(kShowPartStep) != 0) {
            return false;
        }
        uint8_t part = Ram8(kShow);
        for (int n = 0; n <= kShowLast / 2 && !Wanted(part, show); n++) {
            part = part >= kShowLast ? 0 : part + 2;
        }
        SetRam8(kShow, part);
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
        return machine.frame > kBootFrames && Ram8(kShowStep) != 0;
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

void ModesState(Archive &ar) {
    beat::State(ar);
    ViewerState(ar);
}

void DescribeViewer(beat::Description &d); // viewer.cpp

void RegisterModes() {
    beat::Description d;
    DescribeViewer(d);
    d.shows = {"The title only", "The demonstrations only", "The story and the characters", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the title, only the demonstration fights, "
                   "only the story and the characters, or only the ranking, over and over.";
    d.showBegun = ShowBegun;
    d.canStart = ShowBegun;
    d.credit = [] { SetRam8(Slot(0) + kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(Slot(0) + kCredits)); };
    d.inGame = [] { return Ram8(kInGame) != 0; };
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    beat::Register(d);
    AddHook(kShowRuns, "ShowRuns", ShowRuns);
}

} // namespace cps2recomp
