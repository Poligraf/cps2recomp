// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dungeons & Dragons: Shadow over Mystara: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the
// game.
//
// Attract mode leaves out the parts of the show not wanted by moving the show's part (ddsom.h, kShowPart) on to the next
// part that is, while the part is setting itself up (its own step 0): the part before has ended as it always does, and
// the game goes on from there as it would have. The show's sound is on whatever the board's demo sound says (A5+27).
// The characters' files come between the demonstrations, in the same parts: they are not a show of their own.
#include "beat.h"
#include "ddsom.h"
#include "state.h"

namespace cps2recomp {

namespace {
    using namespace ddsom;

    enum { kShowAll, kShowStory, kShowDemonstrations };
    constexpr int kBootFrames = 420; // (the board's start: the show begins at about frame 405)

    bool Wanted(ShowPart part, int show) {
        return (show == kShowStory && part == ShowPart::Story) || (show == kShowDemonstrations && part == ShowPart::Demonstrations);
    }

    // A part not wanted, as it begins: on to the next that is, round the show's loop (after 12 it begins again at 2)
    uint8_t NextPart(uint8_t part) {
        return part + 2 >= kShowEnd ? kShowFirst : static_cast<uint8_t>(part + 2);
    }
    void AttractFrame() {
        const int show = beat::AttractShow();
        const uint8_t part = Ram8(kShowPart);
        if (show == kShowAll || Ram8(kShow) == 0 || Ram8(kShowPartStep) != 0 || part >= kShowEnd || Part(part) == ShowPart::Other ||
            Wanted(Part(part), show)) {
            return;
        }
        for (uint8_t next = NextPart(part); next != part; next = NextPart(next)) {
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
    if (beat::ScoreAttack()) {
        SetRam8(kSetContinue, 0);
    }
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ar.Pod(g_demoSound);
    ar.Pod(g_demoSoundSet);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The story only", "The demonstrations only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the story, or only the demonstration fights and the "
                   "characters' files between them, over and over.";
    // (the show's first part set up, as it begins; or, with the story not wanted, once it has ended, run unseen: it sets up
    // the screen the parts after it take over, and the demonstrations begun straight from the board's start show
    // garbage for twenty seconds)
    d.showBegun = [](const Machine &) {
        return Ram8(kShow) != 0 && (beat::AttractShow() == kShowStory || Ram8(kShowPart) != kShowFirst);
    };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = [] { return Ram8(kGameOn) != 0; };
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    beat::Register(d);
}

} // namespace cps2recomp
