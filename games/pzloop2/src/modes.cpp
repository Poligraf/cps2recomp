// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puzz Loop 2: the map of Stage, and the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game. The model
// viewer is in model.cpp.
//
// Score attack and the viewers get into a game the way a player does: a credit and Start. The choice of a mode is then made for
// them (Stage), and a viewer's stage put in where the game's own first would be (game.cpp, StageChosen). In the viewers nothing has
// its turn but the stage itself.
#include "beat.h"
#include "places.h"
#include "pzloop2.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);
void ModelFrame();

// --- the map ---

namespace {
    constexpr int kStagesEach = 5;
    struct Course {
        int row, before, way; // (the row it is in, the first course that leads to it, and by which way)
    };
    constexpr Course kCourses[] = {{0, -1, -1}, {1, 0, 0}, {1, 0, 1}, {2, 1, 2}, {2, 1, 3}, {2, 2, 5}, {3, 3, 6}, {3, 4, 8}, {4, 6, 10}};
    constexpr const char *kStageNames[] = {
        "Stage 1-1, course A",
        "Stage 1-2, course A",
        "Stage 1-3, course A",
        "Stage 1-4, course A",
        "Stage 1-5, course A",
        "Stage 2-1, course B",
        "Stage 2-2, course B",
        "Stage 2-3, course B",
        "Stage 2-4, course B",
        "Stage 2-5, course B",
        "Stage 2-1, course C",
        "Stage 2-2, course C",
        "Stage 2-3, course C",
        "Stage 2-4, course C",
        "Stage 2-5, course C",
        "Stage 3-1, course D",
        "Stage 3-2, course D",
        "Stage 3-3, course D",
        "Stage 3-4, course D",
        "Stage 3-5, course D",
        "Stage 3-1, course E",
        "Stage 3-2, course E",
        "Stage 3-3, course E",
        "Stage 3-4, course E",
        "Stage 3-5, course E",
        "Stage 3-1, course F",
        "Stage 3-2, course F",
        "Stage 3-3, course F",
        "Stage 3-4, course F",
        "Stage 3-5, course F",
        "Stage 4-1, course G",
        "Stage 4-2, course G",
        "Stage 4-3, course G",
        "Stage 4-4, course G",
        "Stage 4-5, course G",
        "Stage 4-1, course H",
        "Stage 4-2, course H",
        "Stage 4-3, course H",
        "Stage 4-4, course H",
        "Stage 4-5, course H",
        "Stage 5-1, course I",
        "Stage 5-2, course I",
        "Stage 5-3, course I",
        "Stage 5-4, course I",
        "Stage 5-5, course I",
    };
} // namespace

Place PlaceOf(int n) {
    n = std::clamp(n, 0, static_cast<int>(std::size(kStageNames)) - 1);
    const int course = n / kStagesEach;
    return {course, kStagesEach * kCourses[course].row + n % kStagesEach};
}
std::vector<const char *> StageNames() {
    return {std::begin(kStageNames), std::end(kStageNames)};
}
int CourseBefore(int course) {
    return kCourses[course].before;
}
int WayTo(int course) {
    return kCourses[course].way;
}

namespace {
    using namespace pzloop2;

    bool ShowOn() {
        return Ram16(kPart) == kPartShow;
    }
    bool GameOn() {
        return Ram16(kPart) >= kPartModeSelect && Ram16(kPart) <= kPartEnding;
    }
    bool InStage() {
        return Ram16(kPart) == kPartGame && Ram8(kGameStep) == kStepPlay;
    }
    bool Fading() {
        return Ram8(kFading) != 0;
    }

    // --- attract mode: its parts that are not wanted are passed ---

    enum { kShowAll, kShowTitleOnly, kShowHowToOnly, kShowDemosOnly, kShowRankingOnly };
    bool ShowTurn(M68K &) {
        if (!beat::AttractMode()) {
            return false;
        }
        const uint8_t step = Ram8(kShowStep);
        uint8_t to = step;
        switch (beat::AttractShow()) {
        case kShowTitleOnly: to = step > kShowTitle ? kShowBegins : step; break;
        case kShowHowToOnly: to = kShowHowTo; break;
        case kShowDemosOnly: to = kShowDemonstration; break;
        case kShowRankingOnly: to = kShowRanking; break;
        default: break;
        }
        if (to != step) {
            SetRam8(kShowStep, to);
        }
        return false;
    }

    // Score attack and the viewers are of Stage, on its first course: chosen for the player
    bool ModeTurn(M68K &c) {
        if (!beat::ScoreAttack() && !beat::Viewing()) {
            return false;
        }
        SetRam8(kMode, 0);
        SetRam8(kCourse, 0);
        c.a[7] -= 4;
        c.Write(c.a[7], 2, kModeTurnOver);
        c.pc = kGameBegins;
        return true;
    }

    // --- the viewers ---

    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (ShowOn()) {
            if (Ram8(kCredits) == 0) {
                SetRam8(kCredits, 1);
            }
            machine.players[0] = (frames & 0xC) == 0 ? kStart : 0;
            return false;
        }
        machine.players[0] = (frames & 0xC) == 0 ? kPunch1 : 0; // (how to play is passed)
        return InStage() && !Fading();
    }

    // The guns and the balls, the words and the panel: none in a viewer
    bool NotInViewer(M68K &c) {
        if (!beat::Viewing() || Ram16(kPart) != kPartGame) {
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

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    ModelFrame();
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The title only", "How to play only", "The demonstrations only", "The rankings only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the opening and the title, or only how to play, or only the "
                   "demonstrations, or only the rankings, over and over.";
    d.showBegun = [](const Machine &) { return ShowOn(); };
    d.canStart = [](const Machine &) { return ShowOn(); };
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = GameOn;
    d.score = [] { return Ram32(kPlayers + kScore); };
    d.stages = StageNames();
    d.toStage = ToStage;
    d.stagePath = [](int, std::vector<beat::Description::Place> &path) { path = {{0, 0}}; }; // (a stage is one screen)
    d.stageCamera = [](int &x, int &y) { x = y = 0; };
    d.view = [](Machine &, int, int, int) {};
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowTurn, "ShowTurn", ShowTurn);
    AddHook(kModeTurn, "ModeTurn", ModeTurn);
    AddHook(kWordsDrawn, "WordsDrawn", NotInViewer);
    AddHook(kNumbersDrawn, "NumbersDrawn", NotInViewer);
    AddHook(kPanelDrawn, "PanelDrawn", NotInViewer);
}

} // namespace cps2recomp
