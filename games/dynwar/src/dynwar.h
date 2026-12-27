// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dynasty Wars (dynwar, USA, B-Board 89624B-?): names for what is known of the game's memory, with how each was found (PROGRESS.md has
// more). The game's base register A5 is FF8000. It runs its parts as tasks (16 records of 16 bytes from FF8004, started by 0006C0 with
// the task's number, times 16, in D0): 0084B4 the show, 0076AA a game, 000DCE who starts.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::dynwar {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(uint32_t offset) {
    return kVars + offset;
}

// The board's tests are over by this frame and its show runs; the title comes at the second
constexpr uint32_t kBootFrames = 250;
constexpr uint32_t kTitleFrame = 1090;

// Credits (word, 9 at the most: 00105C), and that they are not asked for (byte: 000BF2 reads the switch once, as the board starts)
constexpr uint32_t kCredits = At(0x1A2), kNoCoins = At(0x1BA);

// --- what the game is doing ---

// The game's task (byte: 0 when there is none), from Start to its last players' being out
constexpr uint32_t kGameTask = At(0x34);
// The game's step (word; 007800's table) and the step in it: 4 the choice of a hero, 8 the map, C a stage is played, 10 it is won, 14
// the end
constexpr uint32_t kStep = At(0x132), kSubStep = At(0x134);
constexpr uint16_t kStepPlay = 0xC, kPlayOn = 4;
// 0412A2, 0412D2: what each player's place in the panel says while they do not play: to put a coin in, or to join
constexpr uint32_t kAskedToJoin1 = 0x0412A2, kAskedToJoin2 = 0x0412D2;
// The show's parts, each a routine that 0084CC calls in its turn: the ranking, the story, the title (twice), the heroes, a demonstration
constexpr uint32_t kShowRanking = 0x00863E, kShowStory = 0x0086D8, kShowTitle = 0x008C98, kShowHeroes = 0x008814,
                   kShowDemonstration = 0x008550;
// The stage (byte, from 0)
constexpr uint32_t kStage = At(0x1D7);
constexpr int kStages = 8;
// 007B32: the map before a stage is put up
constexpr uint32_t kMapBegins = 0x007B32;
// How long it is since the stage last went on (word, in frames; 006548): at 1E00 the men begin to tire (byte)
constexpr uint32_t kWaited = At(0x1F8), kTiring = At(0x1FA);
// Who plays (byte: a bit each)
constexpr uint32_t kWhoPlays = At(0x155);
// The scores (BCD longs, one after the other)
constexpr uint32_t kScores = At(0x1E2);

// --- the players ---

// Two records of A0 bytes, and the two horses' of 80
constexpr uint32_t kPlayers = At(0x282), kPlayerSize = 0xA0, kHorses = At(0x502);
constexpr uint32_t kThere = 0x00;                  // byte: 1 there, 2 hurt or down, 3 to come
constexpr uint32_t kSeen = 0x01;                   // byte
constexpr uint32_t kPart = 0x02;                   // byte: 2 it can be moved
constexpr uint8_t kCanBeMoved = 2;
constexpr uint32_t kMen = 0x06, kMenShown = 0x08;  // BCD words: how many men are left (999 at the most), and as they were last
constexpr uint32_t kStrength = 0x0A;               // word: what a strike takes
constexpr uint32_t kWho = 0x0D;                    // byte: 0 Shang Fei, 2 Liu Bei, 4 Kuan Yu, 6 Shao Yun
constexpr uint32_t kSecond = 0x0F;                 // byte: 0 for player 1
constexpr uint32_t kX = 0x10, kY = 0x14;           // words: in the picture, up is more
constexpr uint32_t kFrame = 0x22;                  // long: the frame it shows; then its first two words, and its fourth:
constexpr uint32_t kTiles = 0x2A, kLayout = 0x2C, kLook = 0x2E;
constexpr uint32_t kUnder = 0x4E;                  // word: its horse, which is drawn with it
constexpr uint32_t kArms = 0x67, kSkill = 0x68, kLevel = 0x6C; // byte: which arms; BCD word: skill; byte: the level, 0 to 7
constexpr uint8_t kTopLevel = 7;
// How many men there are at most, by hero and level (words, 8 for each); the skill that each level needs (0032E4)
constexpr uint32_t kMostMen = 0x007AD8, kSkillNeeded = 0x0032E4;
// 003600: a player's men (A6) are written; 009F66: a strike took the last of them (A0)
constexpr uint32_t kMenWritten = 0x003600, kLastMan = 0x009F66, kLastManDone = 0x009F70;
// 012628: tactics are used: everything stands still a while, and they cost men
constexpr uint32_t kTactics = 0x012628, kStillA = At(0x1FF), kStillB = At(0x1F6);

// --- the hit tests ---

// All of them go by where things are across, and by the half of the ground. 009F08: a thing (A1) against a player (A0); a player's strike
// (A0, whose place is D5) against a soldier or an arrow (A1; 00A3B0), a rider (00A554), a general (00A5F8), a thing on the ground
// (00A6B0). How far each reaches is two words at A2, and for what is struck at A3: how far to the left, and how wide
constexpr uint32_t kAgainstPlayer = 0x009F08, kAgainstSoldier = 0x00A3B0, kAgainstRider = 0x00A554, kAgainstGeneral = 0x00A5F8,
                   kAgainstThing = 0x00A6B0;

// --- the stage's running ---

// 007D28, each frame of a stage: 009566 who comes, 008E4C everybody's turn, 009EA6 the hit tests, 00AFEE the drawing
constexpr uint32_t kComers = 0x009566;
// In everybody's turn: the players' (008EC2) and the camera's (0064C2): the ground (0064FC) and what is
// behind it (006966); 0064CA after them
constexpr uint32_t kPlayersTurn = 0x008EC2, kCameraTurn = 0x0064C2, kGroundTurn = 0x0064FC, kBackTurn = 0x006966,
                   kCameraDone = 0x0064CA;
// The camera's place across (word), and whether it goes on (byte)
constexpr uint32_t kCameraX = At(0x5792), kGoesOn = At(0x57BC);
// 0065FA: what it waited for is over (A6 the camera's record)
constexpr uint32_t kCameraRecord = At(0x5782), kWaitOver = 0x0065FA;
// 00B046: everything there is is drawn into the list at A4; 00B20A: one thing (A6), with those that go with it
constexpr uint32_t kAllDrawn = 0x00B046, kThingDrawn = 0x00B20A;
// A thing is drawn at kFloorLine - its y down (0 is under the picture)
constexpr int kFloorLine = 240;

} // namespace cps2recomp::dynwar
