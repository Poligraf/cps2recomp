// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom World 2: what the game's own sources add to the port (see PROGRESS.md): straight to the title, a start at any stage, the cheats,
// the modes (modes.cpp) and the music's names (music.cpp).
#include "cworld2j.h"
#include "state.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
int ViewedStage();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace cworld2j;

    // --- "Straight to the title": the board's tests, its notices and the story run unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;
    constexpr uint32_t kSkipMost = 6000; // frames after which the skipping is given up

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        const bool shown = machine.frame > kBootFrames && Ram8(kPicture) == kPictureTitle;
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
            }
            if (g_title.skipping && (shown || GameOn() || machine.testSwitch || machine.frame > kSkipMost)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // --- a start at a stage ---

    // (as the makers' own test mode does, just after this: 00E646)
    bool CourseChoice(M68K &c) {
        const int stage = ViewedStage() > 0 ? ViewedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        const bool first = Ram8(kStage) == 0 && Ram8(kCoursesOver) == 0 && Ram16(kCoursesOver + 1) == 0;
        if (!GameOn() || !first || stage <= 0 || stage > kStages) {
            return false;
        }
        SetRam8(kPicture, static_cast<uint8_t>(stage));
        SetRam8(kStage, static_cast<uint8_t>(stage));
        c.d[1] = stage < kNormalFrom ? 1 : stage < kExpertFrom ? 2 : 3;
        c.pc = kCourseChosen;
        return true;
    }

    // --- the cheats ---

    bool Cheat(const char *name) {
        return GameOn() && !ChoicesLeftOut() && FeatureOn(name);
    }

    bool g_waits = false, g_waited = false; // a question waits for its answer: this frame, and the last one the game ran

    bool QuestionWaits(M68K &) {
        g_waits = true;
        if (Cheat("no_clock")) {
            SetRam16(kClock, 0);
        }
        return false;
    }
    // (what is about to be taken is given first)
    bool Mistake(M68K &c) {
        const uint32_t lives = (c.a[4] & 0xFFFFFF) + kLives;
        if (Cheat("infinite_vitality")) {
            SetRam8(lives, static_cast<uint8_t>(Ram8(lives) + 1));
        }
        return false;
    }
    bool FightOver(M68K &c) {
        const bool right = std::any_of(std::begin(kRightAnswers), std::end(kRightAnswers), [](uint32_t count) { return Ram16(count) != 0; });
        if (!right || !Cheat("one_answer")) {
            return false;
        }
        c.pc = kFightWon;
        return true;
    }
    bool DieLooked(M68K &) {
        const int number = GameOn() && !ChoicesLeftOut() ? FeatureValue("the_die") : 0;
        if (number > 0 && Ram8(kDie) != 0) {
            SetRam8(kDie, static_cast<uint8_t>(number));
        }
        return false;
    }

    void Frame(Machine &machine) {
        g_waited = g_waits;
        g_waits = false;
        ModesFrame(machine);
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x43573220); // CW2
        ar.Pod(g_title);
        ar.Pod(g_waits);
        ar.Pod(g_waited);
    }
} // namespace

void MarkRightAnswer(std::vector<HudBox> &boxes) {
    const int line = Ram8(kRightPlace);
    if (g_waited && Cheat("show_answer") && line < 4) {
        boxes.push_back({121, 124 + 24 * line, 142, 21, 80, 255, 120, 40});
    }
}

// Free play is the board's own (its switch, C's bit 2: 0 is free play): on for the menu's modes too, which begin with no coin
void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests, its notices and the story run unseen.",
                             0});
    game.features.push_back({"start_stage", "Game", "Start at stage",
                             "The stage a new game begins at, in place of the choice of a course. The other courses are still to be crossed.", 0,
                             {
                              "The choice of a course", "Beginner course, stage 1", "Beginner course, stage 2", "Normal course, stage 1",
                              "Normal course, stage 2", "Normal course, stage 3", "Normal course, stage 4", "Normal course, stage 5",
                              "Expert course, stage 1", "Expert course, stage 2", "Expert course, stage 3", "Expert course, stage 4",
                              "Expert course, stage 5", "Expert course, stage 6", "Expert course, stage 7", "Expert course, stage 8",
                              "Expert course, stage 9"}});
    game.features.push_back({"show_answer", "Cheats", "The right answer marked", "The right answer has a green frame."});
    game.features.push_back({"no_clock", "Cheats", "No clock", "There is no hurry to answer: the clock stands still."});
    game.features.push_back({"one_answer", "Cheats", "One right answer wins", "One right answer is all an opponent takes."});
    game.features.push_back({"infinite_vitality", "Cheats", "Infinite vitality", "A mistake takes no vitality."});
    game.features.push_back({"the_die", "Cheats", "The die", "What the die shows.", 0, {"As it falls", "1", "2", "3", "4", "5", "6"}});
    RegisterModes();
    AddHook(kCourseChoice, "CourseChoice", CourseChoice);
    AddHook(kQuestionWaits, "QuestionWaits", QuestionWaits);
    AddHook(kMistake, "Mistake", Mistake);
    AddHook(kFightOver, "FightOver", FightOver);
    AddHook(kDieLooked, "DieLooked", DieLooked);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
