// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mighty! Pang (Mitchell, CPS-2): what the game's own sources need to know of its program (addresses in the game's own ROM and work
// RAM, found by reading the translated code and by watching the game run; see PROGRESS.md).
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp {
namespace mpang {

// The game keeps its variables from FF8000 (A5)
constexpr uint32_t At(uint32_t offset) {
    return 0xFF8000 + offset;
}

// --- the board and the parts of the game ---

constexpr uint32_t kBootFrames = 400;    // the board's start is over
constexpr uint32_t kSettings = 0xFF000C; // the settings as the settings memory has them: coins (word 0's first byte), continue, ...
constexpr uint32_t kCoinMode = At(0xA4), kFreePlay = At(0xA8); // 12h: free play, which has a flag of its own
constexpr uint8_t kCoinModeFreePlay = 0x12;
constexpr uint32_t kCoins1 = At(0x86), kCoins2 = At(0x8E);     // coins to a credit and credits to a coin, a byte each, by chute
constexpr uint32_t kContinue = At(0xA6), kDemoSound = At(0xAA), kLivesSet = At(0xAC), kDifficulty = At(0x134);
constexpr uint32_t kCredits = At(0x8A);    // (decimal)
constexpr uint32_t kTestMenu = At(0xDC);   // the board's test menu is on
constexpr uint32_t kStep = At(0);          // a stage: 4 set up, 8 played, C beaten
constexpr uint16_t kStepPlay = 8;
constexpr uint32_t kScore = At(0xD4);      // player 1's (eight decimal digits)
constexpr uint32_t kGameOn = At(0x117);    // FF: a stage of a game (not one of the show's)
constexpr uint32_t kPlayersIn = At(0x115); // a bit each
constexpr uint32_t kLives = At(0x126);     // left, a byte each
constexpr uint32_t kSecondFrames = At(0x109); // (left of the clock's second)
constexpr uint32_t kStage = At(0x11F);     // its number in the tour's order
constexpr uint32_t kStagesDone = At(0x120); // how many have been gone through (it sets how hard one is)
constexpr uint32_t kMapDone = At(0x112);

// The tour's stages in order: which of the game's stages each is (6B and up: a bonus)
constexpr uint32_t kTourStages = 0x031708;
constexpr uint8_t kBonusStage = 0x6B;

// --- where the program is changed ---

constexpr uint32_t kShowBegins = 0x027342;  // the show, after the board's start and after every game
constexpr uint32_t kShowLogo = 0x027446;    // its parts: the maker's name,
constexpr uint32_t kShowTitle = 0x02755E;   //   the title,
constexpr uint32_t kShowDemo = 0x0273CE;    //   a demonstration,
constexpr uint32_t kShowDemoOver = 0x0273D4;
constexpr uint32_t kShowHowTo = 0x027EBC;   //   how to play (every other time),
constexpr uint32_t kShowRanking = 0x0273EE; //   and a ranking
constexpr uint32_t kDemonstration = 0xFF319A; // (word: which demonstration, 0 to 7)
constexpr uint32_t kModeSelect = 0x02D8C6;  // a game begins: the choice of a mode,
constexpr uint32_t kModeWaits = 0x02DB22;   //   a frame of it,
constexpr uint32_t kModeChosen = 0x02DD36;  //   and its end
constexpr uint32_t kModeChoice = 0xFF33F2;  // 0 Panic, 1 Tour, 2 Expert
constexpr uint32_t kMap = 0x02659A;         // the choice of a place on the map
constexpr uint32_t kPlayerHit = 0x01AC06;   // a player (A6) touched by a ball,
constexpr uint32_t kPlayerMet = 0x01AD02;   //   or by an animal
constexpr uint32_t kHitTests = 0x01AA80;    // who touches what
constexpr uint32_t kDirector = 0x00D1A4;    // what comes into a stage, and whether it is beaten
constexpr uint32_t kClock = 0x021658;
constexpr uint32_t kDrawn = 0x0023CC;       // everybody drawn into the list at A4
constexpr uint32_t kOneDrawn = 0x0027A0;    //   one of them (A6),
constexpr uint32_t kDrawnOver = 0x002488;   //   and the list's end
constexpr uint32_t kPanel = 0x021AC2;       // the panel's words and numbers
// The turns of what is on a stage, a list at a time
constexpr uint32_t kPlayer1Turn = 0x004606, kBallTurns = 0x00E0E6, kEffectTurns = 0x007040, kAnimalTurns = 0x007266, kItemTurns = 0x00972A,
                   kHelperTurns = 0x008EF6;

// --- what is on a stage: records of one shape ---

constexpr uint32_t kPlayers = At(0x24BC), kPlayerSize = 0xC0;
constexpr uint32_t kShots = At(0x263C), kShotSize = 0x60, kShotCount = 20;
constexpr uint32_t kBalls = At(0x2DBC), kBallSize = 0x50, kBallCount = 64;
constexpr uint32_t kAnimals = At(0x4BBC), kAnimalSize = 0x50, kAnimalCount = 8;
constexpr uint32_t kX = 0, kY = 4;      // (up from the bottom)
constexpr uint32_t kThere = 8, kSeen = 9;
constexpr uint32_t kWhich = 0xA, kSizeOf = 0xB;
constexpr uint32_t kColours = 0xD;      // added to its frames' own
constexpr uint32_t kLayer = 0xE;
constexpr uint32_t kFacing = 0x14;
constexpr uint32_t kRoutine = 0x18;     // whose turn it is (a player's shield is in the list of the shots, with this one)
constexpr uint32_t kShieldRoutine = 0x006EE0;
constexpr uint32_t kFrame = 0x1C;       // in its animation
constexpr uint32_t kState = 0x20;       // 4: in play
constexpr uint32_t kSubState = 0x22;
constexpr uint32_t kCaught = 0x41;      // (the dog's: it has been hit)
constexpr uint32_t kRope = 0x40;        // (a shot's: how long it is)
constexpr uint32_t kShield = 0x47;      // (a player's: 1)
constexpr uint32_t kWeapon = 0x50, kWeaponTime = 0x54;
constexpr uint8_t kMissile = 2;         // (of the weapons, and what a shot of it is)

// The boxes: the middle from the thing's place, and half the size, across and up
constexpr uint32_t kPlayerBox = 0x01BD90, kShieldBox = 0x01BDA0, kMissileBox = 0x01C068, kBallBoxes = 0x01C070, kAnimalBoxes = 0x01C0A0;

// Where things are in the picture: across from here, and up from here
constexpr int kPictureLeft = 64, kFloorLine = 240;

} // namespace mpang
} // namespace cps2recomp
