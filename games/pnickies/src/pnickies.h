// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pnickies (Capcom and Compile, CPS-1): what the game's own sources need to know of its program (addresses in the game's own ROM and
// work RAM, found by reading the translated code and by watching the game run; see PROGRESS.md).
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp {
namespace pnickies {

// The game keeps its variables from FF8000 (A5)
constexpr uint32_t At(uint32_t offset) {
    return 0xFF8000 + offset;
}

// --- the board and the parts of the game ---

constexpr uint32_t kBootFrames = 330;  // the board's tests and most of its warning are over
constexpr uint32_t kRegion = At(0x36); // (word) whose board it is: 0 Japan's, 2 the USA's, 4 any other's. The words follow it
constexpr uint16_t kJapan = 0, kUsa = 2;
constexpr uint32_t kDemoSound = At(0x38); // (word) not 0: the show has its sound
constexpr uint32_t kFreePlay = At(0xB1);
constexpr uint32_t kDifficulty = At(0x174); // (word) 0 to 7, read from the switches as the board starts
constexpr uint32_t kVersusGames = At(0xF0); // 0 to 3: one game, the best of three, five or seven

constexpr uint32_t kGameOn = At(0x104); // a game is on, from its choice of a mode on
constexpr uint32_t kPlayersIn = At(0x105);
constexpr uint32_t kVersus = At(0x106);
constexpr uint32_t kGameStep = At(0xF4); // (word) 0 a mode is chosen, 4 the game is set up, 8 played, C over
constexpr uint16_t kStepPlayed = 8;
constexpr uint32_t kFading = At(-0x5BA2); // the picture comes or goes

// The show: which part (word: 0 the title, 4 how to play, 8 what the mode is about, C a demonstration, 10 the ranking, 14 the maker's
// name), how far in it (word), and whether this time round is one player's or two players'
constexpr uint32_t kShowPart = At(0x136), kShowStep = At(0x138), kShowOfTwo = At(0x145);
constexpr uint16_t kPartTitle = 0, kPartSize = 4;
constexpr uint16_t kTitleShown = 4;

// --- the players ---

constexpr uint32_t kPlayers = At(0x764), kPlayerSize = 0xA0;
constexpr uint32_t Player(uint32_t n) {
    return kPlayers + kPlayerSize * n;
}
constexpr uint32_t kStep = 5, kSubStep = 6, kSubSubStep = 7; // where a player's turn is
constexpr uint8_t kStepBursts = 0xA;                         // what has come down is looked at: joined, burst, let fall
constexpr uint8_t kSubStepBurst = 0xC;                       // the cells that are to go burst
constexpr uint32_t kBottle = 0x3C;                           // (long) the cells: eight across (the first and last are walls), fourteen down
constexpr uint32_t kFallsIn = 0x71;                          // frames until the piece comes down by itself, half a cell
constexpr uint32_t kScore = 0x52;                            // (BCD long)
constexpr uint32_t kSpeedLevel = 0x68;                       // the level the speeds are of
// A player's part in the game: a record each, whose byte 8 is what is being done (14: played)
constexpr uint32_t kDoing = At(0x8A4), kDoingSize = 0x10, kDoes = 8;
constexpr uint8_t kPlays = 0x14;
constexpr int kLevels = 99;
// The level a player sees, a record each: the level, and the one last put on the screen (0: none yet)
constexpr uint32_t kLevelRecord = At(0x63C), kLevelRecordSize = 0x20, kLevel = 8, kLevelBefore = 9;
// The pictures behind the players change at these levels (not against each other, which has a pair of its own)
constexpr int kPictureLevels[] = {1, 10, 30, 50};

// What moves behind the players, sixteen records: what each is (2: the pictures change)
constexpr uint32_t kBehind = At(0x984), kBehindSize = 0x40, kBehindCount = 16, kBehindWhat = 2;
constexpr uint8_t kPicturesChange = 2;

// A cell: a word with its joins (0: nothing there; bit 14 there is something, bit 8 it is to burst), and a word with its colour
constexpr uint32_t kCellSize = 4, kCellsAcross = 8;
constexpr uint16_t kCellToBurst = 0x4100;
constexpr int kInnerAcross = 6, kInnerDown = 12;
constexpr uint32_t kMouth = 3 + kCellsAcross; // where a piece comes in: the third across, the second down

// --- where the program is changed ---

constexpr uint32_t kCoinsSetUp = 0x004730;  // the board's coins are set up, right after its region is
constexpr uint32_t kShowTurn = 0x005260;    // a frame of the show
constexpr uint32_t kModeChoice = 0x0066EE;  // a frame of the choice of a mode (A6 the one chosen: 0 alone, 1 against each other, 2 side by
constexpr uint32_t kModeChosen = 0x00679E;  //   side), and what ends it
constexpr uint32_t kLevelSet = 0x007630;    // a player's (A6) game begins: the level (A4) is 1, and its speeds are about to be looked up
constexpr uint32_t kLevelsSet = 0x0075DC;   // a game begins: both levels have just been made 1 (again)
constexpr uint32_t kLevelNew = 0x007878;    // a player's (A6) level (A4) has changed: new pictures if it is one of those levels,
constexpr uint32_t kPicturesNew = 0x0078AA; //   D1 which, with A4 on the stack
constexpr uint32_t kPieceComes = 0x008EBE;  // the next piece comes for a player (A6)
constexpr uint32_t kStarsDrawn = 0x003C32;  // the next piece's stars are known: D3 and D4, 8 with one
constexpr uint32_t kFirstColour = 0x003C44; // its colours are drawn: D0 (six bits) a place in the level's list of them (A0)
constexpr uint32_t kSecondColour = 0x003C54;
constexpr uint32_t kMusicAlone = 0x005092;   // the music of a game is asked for: alone or side by side,
constexpr uint32_t kMusicVersus = 0x00509C;  //   or against each other
constexpr uint32_t kSoundAsked = 0x004F50;   // a sound is: D0
constexpr uint32_t kPlayersTurn = 0x008DAE;  // the players' pieces and bottles
constexpr uint32_t kObjectDrawn = 0x007ED2;  // an object is put in the list
constexpr uint32_t kObjectsDrawn = 0x007EB4; // they all are: A0 the list's end

// --- objects ---

constexpr uint32_t kFramesOf = 0x019C20; // where each picture of the objects is (longs)
constexpr uint32_t kFrameCount = 297;
constexpr uint32_t kObjectTiles = 0x800;

inline bool GameOn() {
    return Ram8(kGameOn) != 0;
}

} // namespace pnickies
} // namespace cps2recomp
