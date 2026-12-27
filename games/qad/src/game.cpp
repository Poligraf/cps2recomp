// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz & Dragons: what the game's own sources add to the port (see PROGRESS.md): straight to the story, start at a stage, questions about
// one thing, the cheats, the modes (modes.cpp), the model viewer (model.cpp) and the music's names (music.cpp). Free play and the
// other settings are the board's own switches (game.cfg), which the game reads as it starts: here they work at once.
#include "machine.h"
#include "qad.h"
#include "state.h"

#include <algorithm>
#include <iterator>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
bool ContinueLeftOut();
bool FreeStart();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace qad;

    // --- "Straight to the story": the board's tests and warnings run unseen ---

    struct Start {
        bool skipping = false, fast = false;
    } g_start;

    void StartFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_start.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_start.skipping) {
                g_start.skipping = FeatureOn("skip_intro");
            }
            if (g_start.skipping && (machine.frame > kBootFrames || machine.testSwitch || GameOn())) {
                g_start.skipping = false;
            }
        }
        if (g_start.skipping != g_start.fast) {
            g_start.fast = g_start.skipping;
            SetFastForward(g_start.fast);
        }
    }

    // --- the switches ---

    // The game works these three out from the switches once, as it starts: one changed since is put in as the game would have it
    void SwitchesFollow(const Machine &machine) {
        if (machine.frame <= kBootFrames || machine.testSwitch) {
            return;
        }
        const uint8_t switches = machine.dip[2];
        const bool free = (switches & 0x04) == 0 || FreeStart();
        if (free != (Ram16(kFreePlay) != 0)) {
            SetRam16(kFreePlay, free ? 1 : 0);
            SetRam8(kFreePlayToo, free ? 1 : 0);
        }
        const uint8_t sound = (switches & 0x20) != 0 ? 1 : 0, goOn = (switches & 0x40) != 0 && !ContinueLeftOut() ? 1 : 0;
        if (Ram8(kDemoSound) != sound) {
            SetRam8(kDemoSound, sound);
        }
        if (Ram8(kContinue) != goOn) {
            SetRam8(kContinue, goOn);
        }
    }

    // --- a game's start ---

    // The stages, each with its first board, and the one finished before it. After stage 1, and after 4, the player chooses which of
    // two boards the next one is
    struct Stage {
        const char *name;
        uint8_t board, done;
    };
    constexpr Stage kStages[] = {{"1", 0, 0xFF}, {"2", 1, 0}, {"3", 3, 2}, {"4", 4, 3}, {"5", 5, 4}, {"6", 7, 6}, {"7", 8, 7}};

    bool GameBegins(M68K &) {
        const int stage = FeatureValue("start_stage");
        if (GameOn() && !ChoicesLeftOut() && stage > 0 && stage < static_cast<int>(std::size(kStages))) {
            SetRam8(kBoard, kStages[stage].board);
            SetRam8(kBoardDone, kStages[stage].done);
        }
        return false;
    }

    // --- the questions ---

    bool CheatsWork() {
        return GameOn() && !ChoicesLeftOut();
    }

    // (what the routine was given: the category and how many answers)
    bool Question(M68K &c) {
        const uint32_t category = c.a[7] + 4, answers = c.a[7] + 5;
        const int about = FeatureValue("questions_about"), fewer = FeatureValue("fewer_answers");
        if (CheatsWork() && about > 0 && Ram8(category) == 0xFF) {
            SetRam8(category, static_cast<uint8_t>(about - 1));
        }
        if (CheatsWork() && fewer > 0 && Ram8(answers) > 4 - fewer) {
            SetRam8(answers, static_cast<uint8_t>(4 - fewer));
        }
        return false;
    }
    bool NextQuestion(M68K &) {
        if (CheatsWork() && FeatureOn("one_answer") && Ram16(kNeeded) > 1) {
            SetRam16(kNeeded, 1);
        }
        return false;
    }
    bool NoAnswerYet(M68K &c) {
        if (CheatsWork() && FeatureOn("no_clock") && (c.d[5] & 0xFFFF) == 0) {
            c.d[5] |= 1; // (the clock's next light never goes out)
        }
        return false;
    }
    bool LosesVitality(M68K &c) {
        if (!CheatsWork() || !FeatureOn("infinite_vitality")) {
            return false;
        }
        c.d[0] = Ram16(kVitality + 2u * (Ram16(c.a[7] + 4) & 1));
        Return(c);
        return true;
    }
    bool DieThrown(M68K &c) {
        const int shows = FeatureValue("the_die");
        if (CheatsWork() && shows > 0) {
            c.d[3] = (c.d[3] & 0xFFFFFF00u) | static_cast<uint32_t>(std::clamp(shows, 1, 6));
        }
        return false;
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        SwitchesFollow(machine);
        StartFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x51554144); // QUAD
        ar.Pod(g_start);
    }
} // namespace

// Where the right answer is, for the cheat that marks it: its line in the lower box
void RightAnswer(std::vector<HudBox> &boxes) {
    if (!CheatsWork() || !FeatureOn("show_answer") || Ram8(kAsking) == 0 || (Ram8(kAnswered) & 0x18) != 0 || Ram8(kRightAnswer) > 3) {
        return;
    }
    boxes.push_back({84, 116 + 24 * Ram8(kRightAnswer), 184, 23, 80, 255, 120, 40});
}

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    std::vector<const char *> stages;
    for (const Stage &stage : kStages) {
        stages.push_back(stage.name);
    }
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin: the board's own free play.",
                             kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the story",
                             "Goes straight to the story and the title when the game starts or resets: the board's tests and its "
                             "warnings run unseen.",
                             0});
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the stage chosen.", 0, stages});
    game.features.push_back({"questions_about", "Game", "Questions about",
                             "Every question is of the category chosen (but for those the players choose the category of).", 0,
                             {"Everything", "Art", "Books", "Entertainment", "Food and drink", "Geography", "Health", "History", "Pot pourri",
                              "Movies", "Music", "Mythology", "Science", "Sports", "Television"}});
    game.features.push_back({"show_answer", "Cheats", "The right answer marked", "The right answer has a green frame."});
    game.features.push_back({"fewer_answers", "Cheats", "Answers", "How many answers a question has to choose from.", 0,
                             {"As the game has it", "Three", "Two"}});
    game.features.push_back({"one_answer", "Cheats", "One right answer wins", "Any opponent is beaten with one right answer."});
    game.features.push_back({"no_clock", "Cheats", "No clock", "There is no hurry to answer: the clock stands still."});
    game.features.push_back({"infinite_vitality", "Cheats", "Infinite vitality", "A wrong answer takes no vitality."});
    game.features.push_back({"the_die", "Cheats", "The die", "What the die shows, whenever it is thrown.", 0,
                             {"As it falls", "1", "2", "3", "4", "5", "6"}});
    RegisterModes();
    AddHook(kGameBegins, "GameBegins", GameBegins);
    AddHook(kQuestion, "Question", Question);
    AddHook(kNextQuestion, "NextQuestion", NextQuestion);
    AddHook(kNoAnswerYet, "NoAnswerYet", NoAnswerYet);
    AddHook(kLosesVitality, "LosesVitality", LosesVitality);
    AddHook(kDieThrown, "DieThrown", DieThrown);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
