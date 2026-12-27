// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
//
// The show is a task of its own (009E6C, started at 006BC6) that goes round a loop (009EC8): a frame's wait, the story
// (00A1AA), then three times the title (009F1A), a demonstration (00A058: a game of the game's own task, 00AD64, with
// no credit paid), the score ranking (00A13A), the character ranking (00A5B4) and the characters' profiles (00A60C).
// Attract mode leaves a part out by returning from its routine as it is called; the show goes on to the next, and the
// loop's wait keeps it from going round with no frame passing. The show's sound is on whatever the board's demo sound
// says (board.cpp).
#include "beat.h"
#include "wof.h"

namespace cps2recomp {

namespace {
    using namespace wof;

    enum { kEverything, kOnlyStory, kOnlyDemonstrations, kOnlyCharacters };

    // A part's routine is called: left out if it is not wanted (-1: wanted only with everything)
    template <int kShow> bool Part(M68K &c) {
        const int show = beat::AttractShow();
        if (show == kEverything || show == kShow || !beat::AttractMode()) {
            return false;
        }
        Return(c);
        return true;
    }

    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }
} // namespace

// Whether the player's own choices (free play, the cheats, where a game starts, the board's settings for the show's
// sound and continuing) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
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

void DescribeViewer(beat::Description &d); // viewer.cpp

void RegisterModes() {
    beat::Description d;
    DescribeViewer(d);
    d.shows = {"The story only", "The demonstrations only", "The characters only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the story (Akkila-Orkhan's conquest), only "
                   "the demonstrations, or only the character ranking and the characters' profiles, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kShowFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kShowFrames; };
    d.credit = [] { SetRam8(kChute + kChuteCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kChute + kChuteCredits)); };
    d.inGame = [] { return Ram8(kGameOn) != 0; };
    d.score = [] { return FromBcd(Ram32(kScores)); };
    beat::Register(d);
    AddHook(HookAt(kShowTitle), "ShowTitle", Part<-1>);
    AddHook(HookAt(kShowStory), "ShowStory", Part<kOnlyStory>);
    AddHook(HookAt(kShowDemonstration), "ShowDemonstration", Part<kOnlyDemonstrations>);
    AddHook(HookAt(kShowScores), "ShowScores", Part<-1>);
    AddHook(HookAt(kShowCharacterRanking), "ShowCharacterRanking", Part<kOnlyCharacters>);
    AddHook(HookAt(kShowProfiles), "ShowProfiles", Part<kOnlyCharacters>);
}

} // namespace cps2recomp
