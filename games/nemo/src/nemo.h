// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Nemo (nemo, World 901130): names for what is known of the game's memory, with how each was found (PROGRESS.md has more). The game's
// base register A5 is FF8000. It runs its parts as tasks (16 records of 32 bytes, started by 000D88 with the task's place in D0): 0085E6
// the show, 0095A8 who starts, 009826 who joins and continues, 00A240 a game.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::nemo {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return 0xFF0000 | ((kVars + static_cast<uint32_t>(offset)) & 0xFFFF);
}

// The board's tests are over by this frame and its show runs; the title comes at the second
constexpr uint32_t kBootFrames = 600;
constexpr uint32_t kTitleFrame = 1290;

// Credits (BCD byte, 9 at the most: 001DBA), and that they are not asked for (byte: 001BF6 reads the switch once, as the board starts)
constexpr uint32_t kCredits = At(0x2AB), kNoCoins = At(0x2AD);

// --- what the game is doing ---

// What is under way (words; 00A33C's table and those in it): in a game 2, then 0 a stage is announced, 2 it is played, 4 it is won, 6 the
// game is lost; in a stage, 2 it is under way
constexpr uint32_t kStep = At(0x00), kPart = At(0x04), kSubStep = At(0x08);
constexpr uint16_t kStepRuns = 2, kPartStage = 2, kPlayed = 2;
// The show runs, not a game (byte)
constexpr uint32_t kShowRuns = At(0x2A6);
// The show's parts, each a routine called in its turn (008644's table; which: kStep) until it says that the next is due
constexpr uint32_t kShowRanking = 0x0094A2, kShowName = 0x00884E, kShowTitle = 0x008712, kShowStory = 0x0088CC, kShowDemo = 0x00930E;
// 003030: a new game's first stage is put up. The stage (word): its place in the game's list, which leads from 0 to 2, 4, 5, 6, 7 and 8
// (00A542); 1 and 3 are never played
constexpr uint32_t kFirstStage = 0x003030, kStage = At(0x514);
// 004D56: the clock's turn
constexpr uint32_t kClockTurn = 0x004D56;
// The most vitality (word): the board's setting
constexpr uint32_t kMostVitality = At(0x504);

// --- the players ---

constexpr uint32_t kPlayers = At(0x300), kPlayerSize = 0x100;
constexpr uint32_t kThere = 0x00;                       // byte: 0 not there
constexpr uint32_t kPlayersPart = 0x02;                 // byte: 2 he can be moved
constexpr uint8_t kCanBeMoved = 2;
constexpr uint32_t kX = 0x06, kY = 0x0A;                // words: in the stage, up is more
constexpr uint32_t kFrame = 0x14;                       // long: the frame it shows
constexpr uint32_t kStrength = 0x2A;                    // word: what a blow takes, and what an enemy has left
constexpr uint32_t kVitalityShown = 0x42;               // word: the vitality as it was last
constexpr uint32_t kInTheAir = 0x48;                    // byte: 0 on his feet
constexpr uint32_t kSecond = 0x86;                      // byte: 0 for player 1
constexpr uint32_t kFlash = 0x87, kSuper = 0x8C, kSuperLeft = 0x8D; // bytes: the super attack: its colours, that there is one, how many
constexpr uint32_t kVitality = 0x8E;                    // word
constexpr uint32_t kLives = 0x98;                       // BCD byte
constexpr uint32_t kScore = 0xA8;                       // BCD long
constexpr uint32_t kReach = 0xB0;                       // byte: how long the sceptre is, 0 to 3
// 00D8A2: the players' turn
constexpr uint32_t kPlayersTurn = 0x00D8A2;
// 03E502: a hit takes D0 from a player (A6)
constexpr uint32_t kHit = 0x03E502;
// 041280: a player's blow (A6) is about to be tested; 04132C the end of that, with the blow's place and how far it reaches (words)
constexpr uint32_t kBlow = 0x041280, kBlowReady = 0x04132C;
constexpr uint32_t kBlowX = At(-0x74E6), kBlowY = At(-0x74E4), kBlowLeft = At(-0x74E2), kBlowDown = At(-0x74E0), kBlowWide = At(-0x74DE),
                   kBlowTall = At(-0x74DC);

// --- everything there is ---

// A thing's record is like a player's. How its colours are changed (word), and whether they are (byte: 1 for that set)
constexpr uint32_t kSeen = 0x01, kColours = 0x10, kColoursChanged = 0x12;

// --- the hit tests ---

// All of them compare two boxes: each has how far it goes to the left and its width, how far down and its height (words), in the tables
// below, by a number in the frame shown (word at +6; for a player's, the byte at +7). Each of these finds one, of the thing A2 (the
// first, of the player A6): where a player can be hit, a shot's, where an enemy can be hit, and an enemy's that hurts
constexpr uint32_t kPlayersBox = 0x03F5C8, kShotsBox = 0x03F61A, kEnemysBox = 0x03F5DE, kEnemysHarm = 0x03F5F2;
constexpr uint32_t kPlayersBoxes = 0x03B3B2, kShotsBoxes = 0x03B4DA, kEnemysBoxes = 0x03B5CA, kEnemysHarms = 0x03B7F2;

// --- the stage's running ---

// 00A41A, each frame of a stage: 00A5B0 everybody's turn (03BAAA the camera's), 0520F6 who comes, 03E484 the hit tests, 056BB4 the drawing
constexpr uint32_t kTurns = 0x00A5B0, kCameraTurn = 0x03BAAA, kComers = 0x0520F6, kHitTests = 0x03E484;
// 03BCCC: the camera is moved as the stage has it; 03CC62: ...and what comes into the picture is put into the second scroll screen. The
// camera's record: its place (longs), which way it goes (bytes: 0 on, 2 back; 4 up, 6 down), how far it went (longs), its speed (words),
// and its place again, for everything that is drawn
constexpr uint32_t kCameraMoved = 0x03BCCC, kCameraDrawn = 0x03CC62;
constexpr uint32_t kCamera = At(0x5A0), kWayAcross = 0x36, kWayUp = 0x37, kSpeedX = 0x58, kSpeedY = 0x5A, kWentX = 0x5C, kWentY = 0x60,
                   kViewX = 0x64, kViewY = 0x68;
// 056BDA: everything there is has been drawn, into the list at A0; 05703A: one thing (A1) is. How many objects there is still room for
// (word)
constexpr uint32_t kAllDrawn = 0x056BDA, kThingDrawn = 0x05703A, kObjectsLeft = At(0x28E);
// A thing is drawn at kFloorLine - (its y - the camera's) down
constexpr int kFloorLine = 240;

} // namespace cps2recomp::nemo
