// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz Nanairo Dreams: what the game's own sources add to the port (see PROGRESS.md): straight to the title, a start in any month, the
// cheats, the board's settings (board.cpp), the modes (modes.cpp) and the music's names (music.cpp).
#include "qndream.h"
#include "state.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
int ViewedMonth();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void RegisterBoard(); // board.cpp
void BoardFrame(Machine &machine);
void BoardState(Archive &ar);

namespace {
    using namespace qndream;

    // --- "Straight to the title": the board's tests, its notices and the story run unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;
    constexpr uint32_t kSkipMost = 7000; // frames after which the skipping is given up

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        const bool shown = machine.frame > kBootFrames && Ram16(kShowPart) == kPartTitle && Ram16(kShowStep) >= kTitleShown;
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

    // --- a start in a month ---

    bool DaySet(M68K &) {
        const int month = ViewedMonth() >= 0 ? ViewedMonth() : ChoicesLeftOut() ? 0 : FeatureValue("start_month");
        if (GameOn() && month > 0 && month < static_cast<int>(std::size(kMonths))) {
            const uint8_t *start = Program(kStarts + 8 * kMonths[month]);
            const auto word = [start](int n) { return static_cast<uint16_t>(start[2 * n] << 8 | start[2 * n + 1]); };
            SetRam16(kDay, word(0));
            SetRam16(kBoardOffset, word(1));
            SetRam32(kBoardPlace, static_cast<uint32_t>(word(2)) << 16 | word(3));
        }
        return false;
    }

    // --- the cheats ---

    bool CheatsWork() {
        return GameOn() && !ChoicesLeftOut();
    }
    bool Cheat(const char *name) {
        return CheatsWork() && FeatureOn(name);
    }

    bool ClockTicks(M68K &c) {
        if (!Cheat("no_clock")) {
            return false;
        }
        Return(c);
        return true;
    }
    // (what is about to be taken is given first)
    bool Mistake(M68K &c) {
        const uint32_t left = (c.a[4] & 0xFFFFFF) + kMistakesLeft;
        if (Cheat("infinite_mistakes")) {
            SetRam8(left, static_cast<uint8_t>(Ram8(left) + 1));
        }
        return false;
    }
    bool RightAnswer(M68K &c) {
        if (Cheat("one_answer")) {
            c.d[1] = (c.d[1] & 0xFFFFFF00u) | std::max<uint32_t>(c.d[1] & 0xFF, Ram8((c.a[6] & 0xFFFFFF) + kNeeded));
        }
        return false;
    }
    bool AffectionAdded(M68K &c) {
        const int more = CheatsWork() ? FeatureValue("affection") : 0;
        if (more > 0) {
            const uint32_t added = (c.a[6] & 0xFFFFFF) + kAffection;
            SetRam16(added, static_cast<uint16_t>(Ram16(added) << more));
        }
        return false;
    }
    bool RouletteStops(M68K &c) {
        const int number = CheatsWork() ? FeatureValue("the_roulette") : 0;
        const uint32_t roulette = c.a[6] & 0xFFFFFF;
        if (number > 0 && Ram16(roulette + kRouletteTurn) == 0) {
            SetRam8(roulette + kRouletteNumber, static_cast<uint8_t>(number));
        }
        return false;
    }

    void Frame(Machine &machine) {
        BoardFrame(machine);
        ModesFrame(machine);
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        BoardState(ar);
        ar.Mark(0x514E4452); // QNDR
        ar.Pod(g_title);
    }
} // namespace

void MarkRightAnswer(std::vector<HudBox> &boxes) {
    if (!Cheat("show_answer") || Ram16(kGameStep) != kStepDate || Ram16(kGamePart) != kPartQuestions || Ram8(kQuestion + kAnswered) != 0) {
        return;
    }
    const int place = Ram8(kQuestion + kRightPlace) / 4;
    if (Ram16(kQuestion + kQuestionStep) != kAnswersShown || place > 3) {
        return;
    }
    boxes.push_back({62 + 160 * (place / 2), 175 + 16 * (place % 2), 132, 17, 80, 255, 120, 40});
}

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests, its notices and the story run unseen.",
                             0});
    game.features.push_back({"start_month", "Game", "Start in", "The month a new game begins in: its last day is always September 30.", 0,
                             {"April, as the game has it", "May", "June", "July", "August", "September"}});
    game.features.push_back({"show_answer", "Cheats", "The right answer marked", "The right answer has a green frame."});
    game.features.push_back({"no_clock", "Cheats", "No clock", "There is no hurry to answer: the clock stands still."});
    game.features.push_back({"one_answer", "Cheats", "One right answer is enough", "One right answer is all any of the girls' questions take."});
    game.features.push_back({"infinite_mistakes", "Cheats", "Infinite mistakes", "A wrong answer takes no chance away."});
    game.features.push_back({"affection", "Cheats", "Affection", "How much a good answer counts with the girls.", 0,
                             {"As the game has it", "Twice", "Four times"}});
    game.features.push_back({"the_roulette", "Cheats", "The roulette", "Where the board's roulette stops.", 0,
                             {"As it falls", "1", "2", "3", "4", "5", "6"}});
    RegisterBoard();
    RegisterModes();
    AddHook(kDaySet, "DaySet", DaySet);
    AddHook(kClockTicks, "ClockTicks", ClockTicks);
    AddHook(kWrongAnswer, "WrongAnswer", Mistake);
    AddHook(kNoAnswer, "NoAnswer", Mistake);
    AddHook(kRightAnswer, "RightAnswer", RightAnswer);
    AddHook(kAffectionFirst, "AffectionFirst", AffectionAdded);
    AddHook(kAffectionSecond, "AffectionSecond", AffectionAdded);
    AddHook(kAffectionFirstToo, "AffectionFirstToo", AffectionAdded);
    AddHook(kAffectionSecondToo, "AffectionSecondToo", AffectionAdded);
    AddHook(kRouletteStops, "RouletteStops", RouletteStops);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
