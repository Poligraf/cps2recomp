// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puzz Loop 2 (Mitchell, CPS-2): what the game's own sources need to know of its program (addresses in the game's own ROM and work
// RAM, found by reading the translated code and by watching the game run; see PROGRESS.md).
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp {
namespace pzloop2 {

// The game keeps its variables from FF8000 (A5)
constexpr uint32_t At(uint32_t offset) {
    return 0xFF8000 + offset;
}

// --- the board and the parts of the game ---

constexpr uint32_t kBootFrames = 600;    // the board's start is over
constexpr uint32_t kSettings = 0xFF172A; // the settings as the settings memory has them: coins (word 0's first byte), continue, ...
constexpr uint32_t kCoinMode = At(0x2A), kFreePlay = At(0x38); // 12h: free play, which has a flag of its own
constexpr uint8_t kCoinModeFreePlay = 0x12;
constexpr uint32_t kCoins1 = At(0xAC), kCoins2 = At(0xB4);     // coins to a credit and credits to a coin, a byte each, by chute
constexpr uint32_t kContinue = At(0x2E), kDemoSound = At(0x30), kOperation = At(0x32), kDifficulty = At(0x33), kVersusWins = At(0x34),
                   kVersusBalls = At(0x35);
constexpr uint32_t kCredits = At(0xB0);    // (decimal)
constexpr uint32_t kTestMenu = At(0x37);   // the board's test menu is on
constexpr uint32_t kPart = At(0xFE);       // (word)
constexpr uint16_t kPartShow = 2, kPartModeSelect = 4, kPartGame = 6, kPartEnding = 8;

// The show's step: 0 and 2 the maker's name, 4 the opening, 6 the title, 8 how to play, A a demonstration, C a ranking
constexpr uint32_t kShowStep = At(0x17D);
constexpr uint8_t kShowBegins = 0, kShowTitle = 6, kShowHowTo = 8, kShowDemonstration = 10, kShowRanking = 12;

// A game: its mode, where it is in it, and its step
constexpr uint32_t kMode = At(0x16E);      // 0 Stage, 2 Panic, 4 Versus, 6 Power
constexpr uint8_t kModeVersus = 4;
constexpr uint32_t kCourse = At(0x16F);    // Stage's: twice its number
constexpr uint32_t kStage = At(0x16D);     // how many have been gone through, 0 to 24
constexpr uint32_t kGameStep = At(0x10F);  // 6 READY, 8 GO, A played, C over
constexpr uint8_t kStepPlay = 0xA;
constexpr uint32_t kFading = At(0x167);    // the colours come or go
constexpr uint32_t kOutcome = At(0x165);   // FF: a game begins
// Where the map has the players: four times the course, and a byte for each course (1 gone through, 2 there) and way between two
constexpr uint32_t kMapPlace = At(0x204), kMapCourses = At(0x207), kMapWays = At(0x210);

// --- where the program is changed ---

constexpr uint32_t kShowTurn = 0x14CD9E;    // a frame of the show
constexpr uint32_t kModeTurn = 0x152AC0;    // a frame of the choice of a mode,
constexpr uint32_t kModeTurnOver = 0x152ACE;
constexpr uint32_t kGameBegins = 0x153268;  //   and what ends it
constexpr uint32_t kStageChosen = 0x00AD80; // Stage: which stage is next is known
constexpr uint32_t kPlayersTurns = 0x00ABC8; // the guns and the balls
constexpr uint32_t kPlayerOut = 0x00F94E;   // the balls have been in the middle for too long
constexpr uint32_t kPlayerOutAfter = 0x00F952;
constexpr uint32_t kBallsSpeed = 0x0118AA; // how fast a chain's balls are to go is known: D2, 256ths of a dot
constexpr uint32_t kBallsGoOn = 0x0118F2;  // a chain's balls (A6 the one that pushes the others) go on by D1
constexpr uint32_t kBallComes = 0x0112A2;  // a ball is made for a chain (A6: what comes next)
constexpr uint32_t kGunLoads = 0x0105E0;   // the next ball of the gun is chosen: D0
constexpr uint32_t kPlayerTurn = 0x010024; // a player's (A6) turn
constexpr uint32_t kRankingsMade = 0x1962CE; // a score is to be given its place in the rankings, which are there by now
constexpr uint32_t kGunTurns = 0x00FE52;    // a player's (A6) gun turned by the stick
constexpr uint32_t kAllDrawn = 0x0016D6;    // everything there is drawn into the list, from kDrawnTo,
constexpr uint32_t kWordsDrawn = 0x0015E4, kNumbersDrawn = 0x001880, kPanelDrawn = 0x0018E8;
constexpr uint32_t kDrawnTo = At(0x60), kNotDrawn = At(0x5D), kPlaceOnScreen = At(0x80);

// --- the players ---

constexpr uint32_t kPlayers = At(0x1648);
constexpr uint32_t kStep = 3;
constexpr uint8_t kStepAims = 8;        // in play
constexpr uint32_t kX = 0x0E, kY = 0x12;
constexpr uint32_t kWay = 0x2A;         // which way it is turned: four times a number of 180
constexpr uint32_t kScore = 0x104;
constexpr uint32_t kGrace = 0x8C;       // frames for which the balls cannot put them out
constexpr uint8_t kGraceWhole = 0x20;

// --- the balls ---

// A chain is a ring: its end, then every ball from the one nearest the middle
constexpr uint32_t kChains = 0xAA, kChainSize = 0x1A, kChainsMost = 4; // in a player's record: each chain's end
constexpr uint8_t kBallItems = 0x18;   // what a ball is, at 4: a colour, a power ball's (from 10), or an item (from here on)
constexpr uint32_t kBallStep = 2;      // (word)
constexpr uint8_t kBallGoes = 0x10;
constexpr uint16_t kBallBursts = 0x0400;
constexpr uint32_t kBallAfter = 0x44, kBallBefore = 0x40;
constexpr uint32_t kBallPlace = 0x48; // on its rail: a record whose second word is how far is left
constexpr uint8_t kBallShot = 0x10;   // (its first byte) on its way into the chain
constexpr uint8_t kBallEnd = 0x40;    // (its second) the ring's end, which has how little left is near and too near
constexpr uint32_t kNear = 0x4E, kNearest = 0x4C;

// The things there are on the screen but the players and the words: free where bit 0 of the first byte is clear
constexpr uint32_t kThings = 0xFF9888, kThingsEnd = 0xFFE888, kThingSize = 0x50;

} // namespace pzloop2
} // namespace cps2recomp
