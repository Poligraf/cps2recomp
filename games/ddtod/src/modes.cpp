// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dungeons & Dragons: Tower of Doom: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the
// game.
//
// Attract mode leaves out the parts of the show not wanted by moving the show's part (ddtod.h, kShowPart) on to the next
// part that is, while the part is setting itself up (its own step 0): the part before has ended as it always does, and
// the game goes on from there as it would have. The show's sound is on whatever the board's demo sound says (A5+3E,
// which 1235DA reads for every sound the show asks for).
#include "beat.h"
#include "ddtod.h"
#include "state.h"

namespace cps2recomp {

namespace {
    using namespace ddtod;

    enum { kShowAll, kShowStory, kShowDemonstrations, kShowCharacters };
    constexpr int kBootFrames = 420; // (the board's start: the show begins at about frame 405)

    bool Wanted(ShowPart part, int show) {
        return (show == kShowStory && part == ShowPart::Story) || (show == kShowDemonstrations && part == ShowPart::Demonstration) ||
               (show == kShowCharacters && part == ShowPart::Characters);
    }

    // A part not wanted, as it begins: on to the next that is, round the show's loop (24 begins it again)
    void AttractFrame() {
        const int show = beat::AttractShow();
        const uint8_t part = Ram8(kShowPart);
        if (show == kShowAll || Ram8(kShow) == 0 || Ram8(kShowPartStep) != 0 || part >= kShowEnd || Part(part) == ShowPart::Other ||
            Wanted(Part(part), show)) {
            return;
        }
        for (uint8_t next = static_cast<uint8_t>((part + 2) % kShowEnd); next != part; next = static_cast<uint8_t>((next + 2) % kShowEnd)) {
            if (Wanted(Part(next), show)) {
                SetRam8(kShowPart, next);
                return;
            }
        }
    }

    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }

    uint8_t g_demoSound = 0;
    bool g_demoSoundSet = false;
} // namespace

// Whether the player's own choices (free play, the cheats) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    // (the show's sound on while attract mode is, and the board's own setting back after it)
    if (beat::AttractMode() && !g_demoSoundSet) {
        g_demoSound = Ram8(kSetDemoSound);
        g_demoSoundSet = true;
    } else if (!beat::AttractMode() && g_demoSoundSet) {
        SetRam8(kSetDemoSound, g_demoSound);
        g_demoSoundSet = false;
    }
    if (beat::AttractMode()) {
        SetRam8(kSetDemoSound, 1);
        if (!beat::Starting()) {
            AttractFrame();
        }
    }
    // (no continue: the setting, and each chute's copy of it, which is what a fallen player's countdown reads)
    if (beat::ScoreAttack()) {
        SetRam8(kSetContinue, 0);
        for (int n = 0; n < kChuteCount; n++) {
            SetRam8(Chute(n) + kChuteContinue, 0);
        }
    }
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ar.Pod(g_demoSound);
    ar.Pod(g_demoSoundSet);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The story only", "The demonstrations only", "The characters only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the story, only the demonstration fights, or only "
                   "the four characters' files, over and over.";
    // (the show's first part set up, as it begins: the parts not wanted are left out from the first)
    d.showBegun = [](const Machine &) { return Ram8(kShow) != 0; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = [] { return Ram8(kGameOn) != 0; };
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    beat::Register(d);
}

} // namespace cps2recomp
