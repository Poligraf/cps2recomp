// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom World 2: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
#include "beat.h"
#include "cworld2j.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace cps2recomp {

void MarkRightAnswer(std::vector<HudBox> &boxes); // game.cpp

namespace {
    using namespace cworld2j;

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // --- attract mode: its parts that are not wanted are passed ---

    enum { kAll, kStory, kTitle, kHeroes, kRanking };
    int Wanted() {
        return beat::AttractMode() && !GameOn() ? beat::AttractShow() : kAll;
    }
    // A part begins, or goes on: the one that is wanted in its place
    template <int kPart> bool Part(M68K &c) {
        const int wanted = Wanted();
        if (wanted == kAll || wanted == kPart) {
            return false;
        }
        // (the title is drawn anew only after the story's beginning, whose first frame is then the title's)
        const bool fromStory = kPart == kStory;
        if (wanted == kTitle && fromStory) {
            SetRam16(kShowTime, 0);
        }
        c.pc = wanted == kHeroes ? kShowHeroes : wanted == kRanking ? kShowRanking : wanted == kTitle && fromStory ? kShowTitleFrame : kShowStory;
        return true;
    }

    // --- the stages' viewer: a game begun unseen at the stage, whose die then turns for good ---

    struct Viewer {
        bool there = false, drawn = false; // (drawn: this frame's scenery is)
    } g_viewer;

    bool DieTurns(M68K &c) {
        if (!beat::Viewing() || !GameOn()) {
            return false;
        }
        g_viewer.there = true;
        SetRam8(kDie, 0);
        g_viewer.drawn = !g_viewer.drawn;
        if (g_viewer.drawn) { // (the game's own drawing, and back here)
            c.a[7] -= 4;
            SetRam32(c.a[7], kDieTurns);
            c.pc = kDrawAhead;
        }
        return g_viewer.drawn;
    }
    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        machine.players[0] = (frames & 0xC) != 0 || g_viewer.there ? 0 : GameOn() ? kPunch1 : kStart;
        return g_viewer.there;
    }
    void View(Machine &, int, int x, int y) {
        constexpr uint16_t kLong = 9;
        if (!g_viewer.there) {
            return;
        }
        SetRam16(kDieTime, kLong);
        if (x >= 0 && y >= 0) {
            SetRam16(kCameraX, static_cast<uint16_t>(x));
            SetRam16(kCameraY, static_cast<uint16_t>(y));
        }
    }
    // From where the stage begins to its other end, up or down
    void StagePath(int stage, std::vector<beat::Description::Place> &path) {
        const uint8_t *entry = Program(kCameraEnds + 4 * static_cast<uint32_t>(stage));
        const uint8_t *ends = Program(static_cast<uint32_t>(entry[1] << 16 | entry[2] << 8 | entry[3]));
        const auto word = [ends](int n) { return ends[2 * n] << 8 | ends[2 * n + 1]; };
        const int first = Ram16(kCameraY), high = word(1), low = word(2);
        path = {{0, first}, {word(0), std::abs(first - high) < std::abs(first - low) ? low : high}};
    }
} // namespace

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}
int ViewedStage() { // (from 1; 0: none)
    return beat::Viewing() ? std::clamp(beat::ViewedStage(), 0, kStages - 1) + 1 : 0;
}

void ModesBeforeFrame(Machine &machine) {
    if (machine.frame <= 1 || !beat::Viewing()) {
        g_viewer = Viewer{};
    }
    beat::BeforeFrame(machine);
    // (the board's switches, C's: bit 5 off is the show's sound, bit 2 off free play, which the modes begin with)
    if (beat::AttractMode()) {
        machine.dip[2] &= static_cast<uint8_t>(~0x20);
    }
    if (beat::ScoreAttack() || beat::Viewing()) {
        machine.dip[2] &= static_cast<uint8_t>(~0x04);
    }
    if (beat::ScoreAttack()) { // (bit 6 off: no continue)
        machine.dip[2] &= static_cast<uint8_t>(~0x40);
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ar.Pod(g_viewer);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The story only", "The title only", "The four heroes only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only one of its parts, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && !GameOn(); };
    d.credit = [] {}; // (free play is on for it)
    d.credits = [] { return GameOn() ? 0 : 1; };
    d.inGame = GameOn;
    d.score = [] {
        uint32_t score = 0;
        for (uint32_t digit = 0; digit < 8; digit++) {
            score = 10 * score + Ram8(kScore + digit);
        }
        return score;
    };
    d.stages = {
        "Beginner course, stage 1", "Beginner course, stage 2", "Normal course, stage 1", "Normal course, stage 2",
        "Normal course, stage 3", "Normal course, stage 4", "Normal course, stage 5", "Expert course, stage 1", "Expert course, stage 2",
        "Expert course, stage 3", "Expert course, stage 4", "Expert course, stage 5", "Expert course, stage 6", "Expert course, stage 7",
        "Expert course, stage 8", "Expert course, stage 9"};
    d.toStage = ToStage;
    d.stagePath = StagePath;
    d.oneWay = true;
    d.stageCamera = [](int &x, int &y) {
        x = S16(kCameraX);
        y = S16(kCameraY);
    };
    d.view = View;
    d.viewLayers = 0xD; // (not the first scroll screen: the words)
    d.drawnBoxes = MarkRightAnswer;
    beat::Register(d);
    AddHook(kShowStoryFrame, "StoryPart", Part<kStory>);
    AddHook(kShowTitleFrame, "TitlePart", Part<kTitle>);
    AddHook(kShowHeroes, "HeroesPart", Part<kHeroes>);
    AddHook(kShowRanking, "RankingPart", Part<kRanking>);
    AddHook(kDieTurns, "DieTurns", DieTurns);
}

} // namespace cps2recomp
