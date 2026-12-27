// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Willow (willow, World): names for what is known of the game's memory, with how each was found (PROGRESS.md has more). The game's base
// register A5 is FF8000. It runs its parts as tasks (16 records of 32 bytes from FF0000, started by 0015CC with the task's place in D0):
// 0080D0 the show, 0090E8 who starts, 0092D2 a game, 0078F0 the words said.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::willow {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return 0xFF0000 | ((kVars + static_cast<uint32_t>(offset)) & 0xFFFF);
}

// The board's tests are over by this frame and its show runs; the title comes at the second
constexpr uint32_t kBootFrames = 250;
constexpr uint32_t kTitleFrame = 3420;

// Credits (BCD byte, 9 at the most: 001CE2), and that they are not asked for (byte: 001B12 reads the switches once, as the board starts)
constexpr uint32_t kCredits = At(0x2A2), kNoCoins = At(0x2A4);
// Free play in DIP switch A: its coin settings at this
constexpr uint8_t kCoinSwitches = 0x3F, kFreePlaySwitches = 0x38;

// --- what the game is doing ---

// What is under way (words; 0093C0's table and those in it): in a game 2, then 0 the map and the stage's name, 2 it is played, 4 it is
// won, 6 a life is lost; in a stage, 2 it is under way
constexpr uint32_t kStep = At(0x00), kPart = At(0x04), kSubStep = At(0x08);
constexpr uint16_t kStepRuns = 2, kPartStage = 2, kPlayed = 2;
// The show runs, not a game (byte)
constexpr uint32_t kShowRuns = At(0x293);
// The show goes by its steps (008110's table): a round of parts, each a routine called in its turn (008266's table; which: kPart) until it
// says that the next is due, and then the ranking
constexpr uint32_t kShowStory = 0x00827C, kShowHeroes = 0x00851A, kShowTitle = 0x008882, kShowDemo = 0x008CB4, kShowDragon = 0x008EC4,
                   kShowRanking = 0x00907E;
// 002D7C: a player's new game has its first stage put up, and what goes with it is about to be. The stage (word, from 0), and the room of
// the last stage (word: 02D8AA)
constexpr uint32_t kFirstStage = 0x002D78, kFirstStageReady = 0x002D7C, kStage = At(0x344), kRoom = At(0x374);
// 004EA2: the clock's turn
constexpr uint32_t kClockTurn = 0x004EA2;

// --- the hero ---

// Which of the two he is goes with the stage. Lives (BCD byte), score (BCD long), vitality, the most of it and as it was last (bytes),
// the sword's strength, 0 to 6, and the magic's, 0 to 4 (bytes), gold (BCD long)
constexpr uint32_t kLives = At(0x342), kScore = At(0x34A), kVitality = At(0x362), kMostVitality = At(0x363), kVitalityShown = At(0x365);
constexpr uint32_t kSword = At(0x366), kMagic = At(0x367), kGold = At(0x368);
// Whether the game was won (byte: 00B8BC): its last life then ends it
constexpr uint32_t kWon = At(0x388);
constexpr uint8_t kSwordMost = 6, kMagicMost = 4;
// 03A66C: something hurts him
constexpr uint32_t kHit = 0x03A66C;
constexpr uint32_t kHero = At(0x1846);
// What he does (byte: 2 he can be moved), and how (the byte after it: 0 he stands)
constexpr uint32_t kHerosPart = 0x02;
constexpr uint8_t kCanBeMoved = 2, kStands = 0;
// 00BEF8: his turn
constexpr uint32_t kHeroTurn = 0x00BEF8;
// Whether the second player has the turn (byte)
constexpr uint32_t kSecondPlays = At(0x292);

// --- everything there is ---

// A thing's record, the hero's too: whether it is there (byte: 1 it is, 2 it was hit), whether it is seen (byte), its place in the stage
// (words, up is more), the way it faces (byte), how its colours are changed (word) and whether they are (byte), the frame it shows (long),
// its kind (byte), and what a blow takes or an enemy has left (byte)
constexpr uint32_t kThere = 0x00, kSeen = 0x01, kX = 0x06, kY = 0x0A, kFaces = 0x0F, kColours = 0x10, kColoursChanged = 0x12, kFrame = 0x14,
                   kKind = 0x20, kStrength = 0x2A;
// The things of a kind that have had their turn, for the hit tests and the drawing: where their list is (word) and how many (byte)
struct List {
    uint32_t at, count;
};
constexpr List kBlows = {At(0x182A), At(0x1808)};

// --- the hit tests ---

// 039A52: the hit tests; 039A6A: those with the ground are over, those with what hurts come. All of them compare two boxes: each has how
// far it goes to the left and its width, how far down and its height (words), in the tables below, by a number in the frame shown (word at
// +6); a blow has its own in its record
constexpr uint32_t kHitTests = 0x039A52, kHitsTested = 0x039A6A;
constexpr uint32_t kHeroBoxes = 0x03B1C2, kBlowBox = 0x30;
struct Tested {
    List list;
    uint32_t hurt, hurtKinds, harm, harmKinds; // tables, and which test each kind has (bytes: from 80 on, none)
    int whenSet;                               // the test that is made only when this byte of the record is not 0
    uint32_t set;
    int whenClear; // ...and only when its sort (byte) is 0
    int reaches;   // the test of those that reach further: a table of how far across and up (signed bytes), and how far around
    uint32_t reach;
};
constexpr uint32_t kSort = 0x21, kReaching = 0x7E, kReach = 0x7F;
constexpr Tested kThings[] = {
    {{At(0x181E), At(0x1802)}, 0x03AE62, 0x03A07A, 0x03AC4A, 0x03A740, 4, 0x2E, -1, 8, 0x03A8C2},
    {{At(0x1820), At(0x1803)}, 0x03AE62, 0x03A07A, 0x03AC4A, 0x03A740, 4, 0x2E, -1, 8, 0x03A8C2},
    {{At(0x7898), At(0x789A)}, 0x03AE62, 0x03A07A, 0x03AC4A, 0x03A740, 4, 0x2E, -1, 8, 0x03A8C2},
    {{At(0x7488), At(0x748D)}, 0x03B07A, 0x03A4E6, 0x03B07A, 0x03A95A, -1, 0, -1, 2, 0x03AA1C},
    {{At(0x748A), At(0x748E)}, 0x03B07A, 0x03A4E6, 0x03B07A, 0x03A95A, -1, 0, -1, 2, 0x03AA1C},
    {{At(0x1830), At(0x180B)}, 0, 0, 0x03B0D2, 0x03AABC, -1, 0, 4, -1, 0},
    {{At(0x1832), At(0x180C)}, 0, 0, 0x03B0D2, 0x03AABC, -1, 0, 4, -1, 0},
};

// --- the stage's running ---

// 009552, each frame of a stage: the clock, 009EF2 everybody's turn (first 000BC4, the moving colours), the hit tests, 03807C who comes,
// 03B524 the drawing (042602 the second scroll screen's camera, 042F48 the third's, then the things)
constexpr uint32_t kTurns = 0x009EF8, kComers = 0x03807C;
// 04281E: the camera is moved as the stage has it; 04282E: ...and what comes into the picture is put into the second scroll screen. The
// camera's record: its place (longs), and which way it goes (bytes: 0 on, 4 back; 8 up, C down)
constexpr uint32_t kCameraMoved = 0x04281E, kCameraDrawn = 0x04282E;
constexpr uint32_t kCamera = At(0x402), kWayAcross = 0x4C, kWayUp = 0x4D;
// How far it goes in the stage (words)
constexpr uint32_t kCameraLeft = At(0x38C), kCameraRight = At(0x38E), kCameraBottom = At(0x390), kCameraTop = At(0x392);
// 03B55C: everything there is has been drawn, into the list at A0; 03B880: one thing (A1) is. How many objects there is still room for
// (word)
constexpr uint32_t kAllDrawn = 0x03B55C, kThingDrawn = 0x03B880, kObjectsLeft = At(0x29A);
// A thing is drawn at kFloorLine - (its y - the camera's) down
constexpr int kFloorLine = 240;

} // namespace cps2recomp::willow
