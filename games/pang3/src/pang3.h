// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pang! 3: the names of what the port uses of the game (see PROGRESS.md): addresses of the ROM set pang3's program and of its RAM.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp {
namespace pang3 {

// The game keeps its variables from FF8000 (A5)
constexpr uint32_t At(uint32_t offset) {
    return 0xFF8000 + offset;
}

// --- the board and the parts of the game ---

constexpr uint32_t kBootFrames = 300; // the board's start is over (its checks, then its settings read)
// What the settings are copied into (020F2A), and the settings themselves
constexpr uint32_t kFreePlay = At(0xB40), kDemoSound = At(0xB49), kContinue = At(0xB4A), kLivesSet = At(0xB47), kLevel = At(0xB48);
constexpr uint32_t kSetLevel = At(0xB28); // (0-2 how hard)
constexpr uint32_t kSetOthers = At(0xB2B); // (0-1 the lives: 3, 2, 1, 4; 2 free play; 5 demo sound; 6 continue)
constexpr uint32_t kCredits = At(0xB64);     // (word)
constexpr uint32_t kGameOn = At(0xB44);      // FF: a game, from its credit on (0: the show)
constexpr uint32_t kPlayersIn = At(0xB41);   // a bit each
constexpr uint32_t kStep = At(0xAD4);        // a stage: 4 set up, 8 played, C over
constexpr uint16_t kStepPlay = 8;
constexpr uint32_t kPlayed = At(0xBC9);      // FF: the stage is played (0: it is only shown yet, or somebody has been hit)
constexpr uint32_t kMode = At(0xB9C);        // 0 Beginner, 1 Normal, 2 Panic, 3 Expert
constexpr uint8_t kNormal = 1;
constexpr uint32_t kCharacters = At(0xB9E);  // a byte each: 0 Don Tacos, 1 Captain Hog, 2 Pink Leopard, 3 Shiela The Thief
constexpr uint32_t kStage = At(0xBC6);       // from 0
constexpr uint32_t kLives = At(0xBB4);       // left, a byte each
constexpr uint32_t kScore = At(0xBBA);       // player 1's (eight decimal digits)
constexpr uint32_t kSecondFrames = At(0xBAF); // left of the clock's second (its seconds are the byte before)

// --- where the program is changed ---

constexpr uint32_t kShowBegins = 0x0BD51A; // the show's round, after the board's start and after every game: its parts,
constexpr uint32_t kShowTitle = 0x0BD548, kShowHowTo = 0x0BD66A, kShowDemo = 0x0BD714, kShowPlayers = 0x0BD7F0, kShowRanking = 0x0BD962;
constexpr uint32_t kChooseMode = 0x09C3D8; // a game begins: the choice of a mode,
constexpr uint32_t kGameTask = 0x09C61A;   //   the players chosen, the game itself,
constexpr uint32_t kFirstStage = 0x09C8A8; //   and its first stage, in the Normal mode
constexpr uint32_t kPlayerHit = 0x09F220;  // a player touched by a balloon,
constexpr uint32_t kPlayerMet = 0x09F314;  //   or by an animal
constexpr uint32_t kHitTests = 0x09F0BE;   // who touches what
constexpr uint32_t kDirector = 0x0BCB4A;   // what comes into a stage, and whether it is over
constexpr uint32_t kClockTask = 0x09E27C;  // the clock, a task of its own,
constexpr uint32_t kTaskEnds = 0x020A1E;   //   and a task's end
constexpr uint32_t kStageNumber = 0x022368; // the stage's number, on its edge
constexpr uint32_t kJoining = 0x09CD4E;    // a player's place in the panel: his score, or whether he may join
constexpr uint32_t kPlayer1Turn = 0x0A16F0;
constexpr uint32_t kPlayersDrawn = 0x09EC0E, kOneDrawn = 0x09EE60;

// --- what is on a stage: records of one shape ---

constexpr uint32_t kPlayers = At(0x2B78), kPlayerSize = 0xC0;
// The lists of the rest, one after another: from the shots to the least of the effects
constexpr uint32_t kOthers = At(0x2CF8), kOthersEnd = At(0x7D38);
constexpr uint32_t kThere = 0, kSeen = 1; // (1: there)
constexpr uint32_t kWhich = 2, kCharacter = 3, kKind = 3;
constexpr uint32_t kColours = 6;          // 80 and which set, in place of its frames' own
constexpr uint32_t kMirrored = 7;
constexpr uint32_t kState = 8;            // (a player's: 4 plays, 8 has been hit)
constexpr uint32_t kFrame = 0x12;         // a step's picture
constexpr uint32_t kX = 0x20, kY = 0x24;  // (up from the bottom)
constexpr uint32_t kFlashing = 0x3F;      // (a player's: how long nothing touches him yet)
constexpr uint32_t kRope = 0x40, kTip = 0x44; // (a shot's: how long, and how high)
constexpr uint32_t kTipX = 0x42;
constexpr uint32_t kWeapon = 0x50, kWeaponTime = 0x5A;
constexpr uint32_t kShield = 0x7C;        // (a player's: 1)
constexpr uint8_t kPowerWire = 1, kMissile = 2, kSlantWire = 3; // (0 and 4: the harpoon)

// The lists of the hit tests, each filled down from an address, with a count: the shots, the five sizes of balloon, the animals
struct ThingList {
    uint32_t top, count;
};
constexpr ThingList kShotList = {At(0x1DB0), At(0x1C36)}, kAnimalList = {At(0x24B0), At(0x1C44)};
constexpr ThingList kBalloonLists[] = {{At(0x1FB0), At(0x1C3A)}, {At(0x20B0), At(0x1C3C)}, {At(0x21B0), At(0x1C3E)},
                                  {At(0x22B0), At(0x1C40)}, {At(0x23B0), At(0x1C42)}};
// The boxes: the middle from the thing's place, and half the size, across and up; by a number each picture has before it
constexpr uint32_t kPlayerBoxes = 0x0A0752, kShieldBox = 0x0A0762, kMissileBox = 0x0A0A2A;
constexpr uint32_t kBalloonBoxes = 0x0A0A32, kAnimalBoxes = 0x0A0A62;

// Where things are in the picture: across from here, and up from here
constexpr int kPictureLeft = 64, kFloorLine = 240;

} // namespace pang3
} // namespace cps2recomp
