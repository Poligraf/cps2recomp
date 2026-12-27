// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
//
// The show is a plain loop of calls (mercs.h), so attract mode leaves a part out by passing its call: the part before
// has ended as it always does, and the loop goes on to the next as it would have. The show's sound is on whatever bank
// C's demo sound says (read for every sound the show asks for, 000A62).
#include "beat.h"
#include "machine.h"
#include "mercs.h"
#include "state.h"

namespace cps2recomp {

namespace {
    using namespace mercs;

    enum { kShowAll, kShowTitles, kShowDemonstrations, kShowStories, kShowRankings };
    constexpr uint64_t kBootFrames = 240; // (the board's start: its settings are worked out, the warning is coming)

    // A call of the show's: passed (its length on) when attract mode does not want its part
    bool Pass(M68K &c, int part, uint32_t length) {
        const int show = beat::AttractShow();
        if (!beat::AttractMode() || beat::Starting() || show == kShowAll || show == part) {
            return false;
        }
        c.pc += length;
        return true;
    }

    uint32_t Digits(uint32_t at) {
        uint32_t value = 0;
        for (uint32_t n = 0; n < kScoreSize; n++) {
            value = value * 10 + (Ram8(at + n) & 0xF);
        }
        return value;
    }
} // namespace

// Whether the player's own choices (free play, the cheats, the Players choice) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    if (beat::AttractMode()) {
        machine.dip[2] &= ~0x20; // (the show's sound on)
    }
    if (beat::ScoreAttack()) {
        machine.dip[2] |= 0x40; // (no continue)
    }
}

void ViewerFrame();             // viewer.cpp
void ViewerState(Archive &ar);  // viewer.cpp
void DescribeViewer(beat::Description &d);

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    ViewerFrame();
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ViewerState(ar);
}

void RegisterModes() {
    beat::Description d;
    DescribeViewer(d);
    d.shows = {"The title only", "The demonstrations only", "The story and the Mercs", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the title, only the demonstrations, only the "
                   "story and the three Mercs, or only the ranking, over and over.";
    // (from the warning on: the show's first part can then be left out as it is called)
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.credit = [] { SetRam8(Credits(0), 1); };
    d.credits = [] { return static_cast<int>(Ram8(Credits(0))); };
    d.inGame = [] { return Ram8(kPlayerState) != 0 || Ram8(kPlayerState + 1) != 0 || Ram8(kPlayerState + 2) != 0; };
    d.score = [] { return Digits(Score(0)); };
    beat::Register(d);
    AddHook(kShowStory, "ShowStory", [](M68K &c) { return Pass(c, kShowStories, 6); });
    AddHook(kShowTitle1, "ShowTitle1", [](M68K &c) { return Pass(c, kShowTitles, 4); });
    AddHook(kShowTitle2, "ShowTitle2", [](M68K &c) { return Pass(c, kShowTitles, 4); });
    AddHook(kShowTitle3, "ShowTitle3", [](M68K &c) { return Pass(c, kShowTitles, 4); });
    AddHook(kShowDemonstration1, "ShowDemonstration1", [](M68K &c) { return Pass(c, kShowDemonstrations, 4); });
    AddHook(kShowDemonstration2, "ShowDemonstration2", [](M68K &c) { return Pass(c, kShowDemonstrations, 4); });
    AddHook(kShowRanking1, "ShowRanking1", [](M68K &c) { return Pass(c, kShowRankings, 4); });
    AddHook(kShowRanking2, "ShowRanking2", [](M68K &c) { return Pass(c, kShowRankings, 4); });
}

} // namespace cps2recomp
