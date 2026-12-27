// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Battle Circuit: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
//
// Attract mode leaves out the parts of the show not wanted by moving the show's part (batcir.h, kShowPart) on to the
// next part that is, on the frame the part before has ended (it steps the part itself, and clears the part's own step):
// the show's task then runs the part it finds, from its start, and the game goes on from there as it would have. The
// show's sound is on whatever the board's demo sound says (A5-2755). The heroes' files are parts of their own between
// the demonstrations, and go with them.
#include "batcir.h"
#include "beat.h"
#include "state.h"

namespace cps2recomp {

namespace {
    using namespace batcir;

    enum { kShowAll, kShowStory, kShowDemonstrations };
    constexpr int kBootFrames = 480; // (the board's start: the show begins at about frame 460)

    bool Wanted(ShowPart part, int show) {
        return (show == kShowStory && part == ShowPart::Story) || (show == kShowDemonstrations && part == ShowPart::Demonstrations);
    }

    // A part not wanted, as it begins: on to the next that is, round the show's loop (after 54 it begins again at 4)
    uint16_t NextPart(uint16_t part) {
        return part + kShowStep > kShowEnd ? kShowFirst : static_cast<uint16_t>(part + kShowStep);
    }
    uint16_t g_lastPart = 0; // the part on the frame before
    void AttractFrame() {
        const int show = beat::AttractShow();
        const uint16_t part = Ram16(kShowPart);
        const bool begun = part != g_lastPart;
        g_lastPart = part;
        if (show == kShowAll || !begun || part == 0 || part > kShowEnd || Part(part) == ShowPart::Other || Wanted(Part(part), show)) {
            return;
        }
        for (uint16_t next = NextPart(part); next != part; next = NextPart(next)) {
            if (Wanted(Part(next), show)) {
                SetRam16(kShowPart, next);
                g_lastPart = next;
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
    } else {
        g_lastPart = Ram16(kShowPart);
    }
    if (beat::ScoreAttack()) {
        SetRam8(kSetContinue, 0);
    }
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ar.Pod(g_demoSound);
    ar.Pod(g_demoSoundSet);
    ar.Pod(g_lastPart);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The story only", "The demonstrations only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the story, or only the demonstration fights and the "
                   "heroes' files between them, over and over.";
    // (the show's first part begun; or, with the story not wanted, the story run unseen: it sets up the screen the parts
    // after it take over)
    d.showBegun = [](const Machine &) {
        const uint16_t part = Ram16(kShowPart);
        return part != 0 && (beat::AttractShow() == kShowStory || part > 0x18);
    };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.inGame = [] { return Ram8(kPhase) != 0; };
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    beat::Register(d);
}

} // namespace cps2recomp
