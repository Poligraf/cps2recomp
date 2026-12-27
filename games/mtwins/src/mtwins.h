// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Twins (mtwins, World 900619): names for what is known of the game's memory, with how each was found (PROGRESS.md has more).
// The game's base register A5 is FF8000. It runs its parts as tasks (16 records of 16 bytes from FF8000): 01153A the show, 0015F8 a
// game, 00181C who starts.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::mtwins {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// The board's tests are over and its first tasks run by this frame; its warning is on the screen until the title comes, at 610
constexpr uint32_t kBootFrames = 240;
constexpr uint32_t kTitleFrame = 610;

// Credits (byte, 9 at the most: 001B1E)
constexpr uint32_t kCredits = At(-0x70C2);

// --- what the game is doing ---

// A game is on (byte: 1 from its first step, 00164C, to the show's beginning again, 01153A)
constexpr uint32_t kGameOn = At(-0x709B);
// The game's step (byte; 001628's table): 8 the names, C the choice of a round, 10 a round is played, 14 it is over, 18 the game is, 1C
// and 20 the end
constexpr uint32_t kStep = At(-0x70A4);
constexpr uint8_t kStepPlay = 0x10;
// The show's parts, each a routine that 01154A calls in its turn: the title, the old book's words, the story, a step that only the
// Japanese set has, the title again, a demonstration, what the Dragon Blue Eyes are, the ranking
constexpr uint32_t kShowTitle = 0x0120BC, kShowBook = 0x01157C, kShowStory = 0x011790, kShowMore = 0x011736, kShowDemonstration = 0x0115D6,
                   kShowEyes = 0x011B7E, kShowRanking = 0x0115FA;
// The round (byte, 1 to 9), and the ones done of the first three (byte: a bit each, and how many, in the upper half)
constexpr uint32_t kRound = At(-0x709C), kRoundsDone = At(-0x7092);
constexpr int kRounds = 9, kChosenRounds = 3;
constexpr uint8_t kFirstThreeDone = 0x47;
// 00F81E: the next round is chosen, or found; 00F942: the players have the choice of the first three, unless one alone is left (00F950,
// with the round in D4: from 0, times 4)
constexpr uint32_t kNextRound = 0x00F81E, kRoundChoice = 0x00F942, kRoundChosen = 0x00F950;
// The round's clock (a BCD word, minutes and seconds) and the frames to its next second (003F60)
constexpr uint32_t kTime = At(-0x7098), kTimeFrames = At(-0x7096);

// --- the players ---

// Two records of C0 bytes
constexpr uint32_t kPlayers = At(-0x6B88), kPlayerSize = 0xC0;
constexpr uint32_t kThere = 0x00, kSeen = 0x01, kLives = 0x03; // bytes
constexpr uint32_t kState = 0x04;                              // byte: 2 on its feet, 4 hurt
constexpr uint8_t kOnItsFeet = 2;
constexpr uint32_t kX = 0x08, kY = 0x0C;                       // words, up is more
constexpr uint32_t kFrame = 0x18;                              // long: the frame it shows
constexpr uint32_t kBox = 0x21;                                // byte: which box it has
constexpr uint32_t kSafe = 0x23;                               // byte: the frames it cannot be hurt for
constexpr uint32_t kOnScreen = 0x30;                           // byte: its place is the picture's
constexpr uint32_t kVitality = 0x32, kVitalityMost = 0x56;     // words
constexpr uint32_t kMagic = 0x3C, kMagicLeft = 0x5B;           // bytes: which it is (even numbers, 4 to C), how many times it can be used
constexpr uint32_t kLevel = 0x47;                              // byte: how strong its sword is, 0 to 7
constexpr uint32_t kNamed = 0x48;                              // byte: its name is given
constexpr uint32_t kScore = 0xB8;                              // BCD long, in tens
constexpr uint8_t kTopLevel = 7;
// What a player who joins is given, by the round after the first three (006D5C, 006D72, 006D86): the sword, the magic and how many. And
// the most vitality, by the sword: with several lives, or with one (006CF8, 006D08, whose switch is at kManyLives)
constexpr uint32_t kLevelGiven = 0x006D9A, kMagicGiven = 0x006DA3, kMagicsGiven = 0x006DAC;
constexpr uint32_t kVitalities = 0x006CF8, kVitalitiesOneLife = 0x006D08, kManyLives = At(0x113A);
// 006296: a player has lost a life; 0090C8: has used magic
constexpr uint32_t kLifeLost = 0x006296, kMagicUsed = 0x0090C8;

// --- the hit tests ---

// 0021E6: something (A0) against what its byte 23 asks: bits 0 and 1 the players' magic and swords, 2 a shield, 3 the players, whom it does not
// harm if its byte 36 is set (coins, say). A box is
// eight bytes: the middle across and half the width, the middle up and half the height, whichever way it faces
constexpr uint32_t kHitTest = 0x0021E6, kTestOf = 0x23, kHarmless = 0x36, kBoxes = 0x067318;
// 0024AE: against a sword (A2), which takes its strength; 0022F2: against one of a list of what the magic is made of, D6 + 1 of them (A2
// where their addresses are); 00267E: against a player (A2)
constexpr uint32_t kAgainstSword = 0x0024AE, kAgainstMagic = 0x0022F2, kAgainstPlayer = 0x00267E, kStrength = 0x32;

// --- the round's running ---

// 00408C: a player who is not there is asked to join (from a task of its own for each: 00405A, 004072)
constexpr uint32_t kAskedToJoin = 0x00408C;
// 001788, each frame of a round: 001DC8 everybody's turn (the last of them the camera's, 001E1C), 002874 the drawing, 001E28 who comes
constexpr uint32_t kTurns = 0x001DC8, kCameraTurn = 0x001E1C, kComers = 0x001E28;
// The players' turns, and the enemies', a list each
constexpr uint32_t kPlayersTurn = 0x00619A;
constexpr uint32_t kEnemyTurns1 = 0x00EE76, kEnemyTurns2 = 0x00EE82, kEnemyTurns3 = 0x00ECEC, kEnemyTurns4 = 0x00F0B8,
                   kEnemyTurns5 = 0x00F17E, kEnemyTurns6 = 0x00F250;
// 00555A: the camera goes after the players, by a list of places with what happens at each (06EF08); 0056DC: it is moved, as its step
// has it (byte: most go somewhere by themselves); 0056F4: the scroll screen's new columns and rows are drawn. Its place (words)
constexpr uint32_t kCameraMoved = 0x0056DC, kCameraDrawn = 0x0056F4, kCameraStep = At(-0x6F3B);
// Its place is the round's own once this is set (byte: 005454). And how the back screen goes with it (byte: 005E96's table)
constexpr uint32_t kCameraSet = At(-0x6F3C), kBackStep = At(-0x6EBB);
constexpr uint8_t kCameraFollows = 0, kCameraWaits = 6, kCameraOrders = 8;
constexpr uint32_t kCameraX = At(-0x6F38), kCameraY = At(-0x6F34);
// 00287C: everything is drawn, in the game's order of lists; 0028CC: and the rest of the list is cleared. 00293C: player 1, with what he
// carries; 002C5C: one thing (A0)
constexpr uint32_t kAllDrawn = 0x00287C, kDrawingOver = 0x0028CC, kHeroDrawn = 0x00293C, kThingDrawn = 0x002C5C;
// A thing is drawn at kFloorLine - its y down (0 is under the picture)
constexpr int kFloorLine = 240;

} // namespace cps2recomp::mtwins
