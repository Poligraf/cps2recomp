// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz Nanairo Dreams (qndream, CPS-2, Japan 960826): names for what is known of the game's program and memory, found by reading the
// translated code and by watching the game run (PROGRESS.md has more). The game's base register A5 is FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::qndream {

constexpr uint32_t At(int32_t offset) {
    return 0xFF8000 + static_cast<uint32_t>(offset);
}

// --- the board's settings (02FCAC puts the settings memory's record in these; 000C20 goes on, once they are read) ---

constexpr uint32_t kSettingsRead = 0x000C20;
constexpr uint32_t kSetCoinMode = At(0xD71), kSetNoContinue = At(0x46C3), kSetDemoSound = At(0x46C1), kSetDifficulty = At(0x46C0),
                   kSetMistakes = At(0x46C6); // (the mistakes a player may make, but one)
constexpr uint32_t kFreePlay = At(0xD68), kStartTwo = At(0xD69), kCoins = At(0xD6C), kCoinTable = 0x02FCE8;
constexpr uint8_t kCoinModeFreePlay = 0x12, kCoinModeStartTwo = 0x11, kCoinModeNew = 0;

// --- the show and a game ---

constexpr uint32_t kBootFrames = 500; // the board's tests are over: the show begins at frame 494
// The show's part (word: 0 the notices, 4 the story, 8 the title, C how to play, 10 the ranking) and that one's step (word); 000CE6 a
// frame of it
constexpr uint32_t kShowPart = At(0x46CC), kShowStep = At(0x46CE), kShowTurn = 0x000CE6;
enum : uint16_t { kPartStory = 0x04, kPartTitle = 0x08, kPartHowTo = 0x0C, kPartRanking = 0x10 };
constexpr uint16_t kTitleShown = 6;
constexpr uint32_t kGame = At(0x280); // byte: 1 from Start to the game's end (FF in the test menu)
constexpr uint32_t kGameStep = At(0x284), kGamePart = At(0x286); // words: what a game is doing (001538), and the part of it
enum : uint16_t { kStepStory = 0x04, kStepBoard = 0x0C, kStepDate = 0x14 }; // its story, the board, a meeting with one of the girls, and
enum : uint16_t { kPartQuestions = 6 };                          //   her questions

// --- the players: records of 100 bytes ---

constexpr uint32_t Player(uint32_t n) {
    return At(0x100 * static_cast<int32_t>(n));
}
constexpr uint32_t kMistakesLeft = 0x63; // byte: at 0 the player's game is over
constexpr uint32_t kScore = 0xAA;        // long

// --- the questions: a record at FF8380 (A6 in its code) ---

constexpr uint32_t kQuestion = At(0x380);
constexpr uint32_t kQuestionStep = 0x04; // word (00481E): A its title, C its words come, E it can be answered, 10 and 12 it is over
constexpr uint16_t kAnswersShown = 0x0E;
constexpr uint32_t kRightPlace = 0x17;   // byte: where the right answer is, by fours (0 left, 4 under it, 8 right, C under that)
constexpr uint32_t kAnswered = 0x2A;     // byte: it is over
constexpr uint32_t kNeeded = 0x30;       // byte: right answers still wanted
// The clock's bar gets shorter (A6 the bar); a wrong answer, and a question nobody answered in time: A4's mistakes left are one less; a
// right one: D1 comes off the right answers wanted
constexpr uint32_t kClockTicks = 0x012DF0, kWrongAnswer = 0x005F18, kNoAnswer = 0x004B12, kRightAnswer = 0x005E72;
// What a player did for a girl is added to her affection (A6 her record: +7E, a word, is how much): player 1, player 2, and the same again
constexpr uint32_t kAffection = 0x7E, kAffectionFirst = 0x00C3E8, kAffectionSecond = 0x00C408, kAffectionFirstToo = 0x00C478,
                   kAffectionSecondToo = 0x00C498;
// The roulette on the board stands still when its turn (A6, +62) is over: +F is the number
constexpr uint32_t kRouletteStops = 0x01265A, kRouletteTurn = 0x62, kRouletteNumber = 0x0F;

// --- the year: from April to September ---

// 0015AC: a game's day (word: month, day) is set, and where that is on the board (a long, a word). The makers' own list of starts, which
// their tests chose from, has a word, a word and a long for each: the day and the same two
constexpr uint32_t kDaySet = 0x0015AC, kDay = At(0x200), kBoardPlace = At(0x360), kBoardOffset = At(0x364), kStarts = 0x00195A;

// The first day of each month (from April) in that list
constexpr uint32_t kMonths[] = {0, 1, 3, 6, 10, 13};

// --- the board: a month's map, 1024 by 512 (00B5E6 draws its eight pieces) ---

constexpr uint32_t kBoardPart = At(0x344), kBoardPartStep = At(0x346); // words: 0 it comes in, 2 the players' turn
constexpr uint16_t kPlayersTurn = 2;
constexpr uint32_t kTurnTime = At(0x368); // word: what is left of it
// Where the map is seen from, across and down (words): the place kept, the one it is at, and the one the board is given
constexpr uint32_t kMapKept = At(0xB80), kMapAcross = At(0xB72), kMapDown = At(0xB76), kMapShown = At(0xCE4);
constexpr int kMapAcrossLeast = 0xC0, kMapAcrossMost = 0x240, kMapDownMost = 0x110; // (its first quarter is empty)
constexpr int kJuly = 3, kMapDownJuly = 0xA0; // (July is by the sea, and has no colours for the sky above that)
constexpr uint32_t kFading = At(0x118A);                      // byte: 0 no fade is on

inline bool GameOn() {
    return Ram8(kGame) == 1;
}

} // namespace cps2recomp::qndream
