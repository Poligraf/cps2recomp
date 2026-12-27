// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Adventure Quiz: Capcom World 2 (cworld2j, CPS-1, Japan 920611): names for what is known of the game's program and memory, found by
// reading the translated code and by watching the game run (PROGRESS.md has more). The game's base register A5 is FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::cworld2j {

constexpr uint32_t At(int32_t offset) {
    return 0xFF8000 + static_cast<uint32_t>(offset);
}

// --- the show and a game ---

constexpr uint32_t kBootFrames = 800;   // the board's tests and its notices are over: the show's story begins at frame 780
constexpr uint32_t kMode = At(-0x5139); // byte:
enum : uint8_t { kModeGame = 2, kModeEnding = 4 };
constexpr uint32_t kPicture = At(-0x710C); // byte: a stage from 1, or
enum : uint8_t { kPictureTitle = 0x13 };   //   the title
constexpr uint32_t kShowTime = At(-0x7132); // word: how long a part of the show has been on
// The show's parts begin at 00878C (the story: 0087E6 a frame of it), 00884E (the title: a frame of it), 008E8A (the heroes) and
// 008F6A (the ranking), one after another
constexpr uint32_t kShowStory = 0x00878C, kShowStoryFrame = 0x0087E6, kShowTitleFrame = 0x00884E, kShowHeroes = 0x008E8A,
                   kShowRanking = 0x008F6A;

// --- the players: records of 2D0 bytes ---

constexpr uint32_t kLives = 0x43;         // byte: the mistakes left
constexpr uint32_t kScore = At(-0x70F0);  // player 1's score: eight digits, a byte each

// --- the stages: 1 and 2 are the beginner course's, 3 to 7 the normal one's, from 8 the expert one's ---

// 00E622: a course is about to be chosen. 00E660: it is (D1 the course, from 1). FF40C9 to FF40CB: the courses that are over
constexpr uint32_t kCourseChoice = 0x00E622, kCourseChosen = 0x00E660, kStage = At(-0x6396), kCoursesOver = At(-0x3F37);
constexpr int kStages = 16, kNormalFrom = 3, kExpertFrom = 8;

// The die: 00E954 is a frame of its turning (over soon: the time left is a word), and 00E962 looks whether it has stopped (its number, 0:
// it has not)
constexpr uint32_t kDieTurns = 0x00E954, kDieLooked = 0x00E962, kDie = At(-0x69D0), kDieTime = At(0x6F88);

// The camera of a stage: across, and up and down (words, of longs), and its ends: a table's long, by stage, points at three words (how far
// across, the highest, the lowest). 00BB32 draws the scenery that comes in at the right, when it is time to
constexpr uint32_t kCameraX = At(-0x6FB0), kCameraY = At(-0x6FAC), kCameraEnds = 0x00D2A8, kDrawAhead = 0x00BB32;

// --- the questions ---

constexpr uint32_t kQuestionWaits = 0x00F1E4; // a frame of a question with its answers there: who answers?
constexpr uint32_t kRightPlace = At(0x6A03);  // byte: the right answer's line, from 0
constexpr uint32_t kClock = At(0x6FA2);       // word: how much of the clock is gone (290: all)
constexpr uint32_t kMistake = 0x00F32E;       // A4's player was wrong, or nobody was in time: a life is about to go
// A question is over: is the fight, and it is. (How many right answers it takes is not to be touched: some opponents take from it, and the
// game does not look whether anything is left.) The right ones so far: player 1's, player 2's, and those given before the fight
constexpr uint32_t kFightOver = 0x00F3BA, kFightWon = 0x00F3D4, kRightAnswers[] = {At(-0x6E0A), At(-0x6B3A), At(-0x5148)};

inline bool GameOn() {
    return Ram8(kMode) == kModeGame || Ram8(kMode) == kModeEnding;
}

} // namespace cps2recomp::cworld2j
