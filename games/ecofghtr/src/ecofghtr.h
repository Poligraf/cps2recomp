// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Eco Fighters (ecofghtru, USA 940215): names for what is known of the game's memory, with how each was found
// (PROGRESS.md has more). The game is Capcom's own: its base register A5 is FF8000 (set at 0000C4) and its variables are
// on both sides of it. Its objects are records whose first words are alike (kInUse to kStrength below); places are in the
// picture's pixels, 64 across and 16 down more than the board's picture shows.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::ecofghtr {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// --- coins and the board's settings ---

// Credits (byte, up to 9): 0019B6 adds a coin's (dumps after 1, 2 and 3 coins); 007F02 takes one as a game starts, 00854E
// as a player joins or goes on
constexpr uint32_t kCredits = At(-0x7D16);
// The game's own free play: the coin mode's last value; 001828 sets a flag (A5-7D14) from it in every frame, Start then takes
// no credit (007EE0) and the screens say FREE PLAY
constexpr uint8_t kCoinModeFreePlay = 9, kCoinModeStartTwo = 8;
// The coins a credit takes and the credits they give (a byte each) for the two chutes, which 0015AE puts there by the coin
// mode from the table at 001604
constexpr uint32_t kCoins1 = At(-0x4B3A), kCoins2 = At(-0x4B32), kCoinTable = 0x001604;

// The board's settings, in the variables the test menu edits itself (found by stepping each option of its System
// Configuration with Right and reading them after each press, the names from its pictures):
//   coin mode (0-9: 1 coin 1 credit, 1-2, 1-3, 1-4, 1-6, 2-1, 3-1, 4-1, 2 to start and 1 to go on, free play; 0)
//   continue (0 off, 1 on; on)
//   difficulty (0-7, shown 1-8; 4, shown 5)
//   extend (0: at 400,000 and 800,000; 1: at 600,000 and 1,000,000; 2: only at 600,000; 3: none; 0)
//   ships (0-3: 2 to 5, the test menu's "initial players"; 1, three)
//   sound (0 stereo, 0x80 mono), flip (0, 1), demo sound (0 off, 1 on; off)
constexpr uint32_t kSetCoinMode = At(-0x7D23), kSetContinue = At(-0x7D34), kSetDifficulty = At(-0x7D28), kSetExtend = At(-0x7D22),
                   kSetShips = At(-0x7D20), kSetDemoSound = At(-0x7D29);
// Three routines work them out into what the game plays by, one after another as the board starts (000136 to 00013E) and as
// the test menu's page is left (002732): 0015AE the coins, 001618 the difficulty's and the extend's tables, 00180C the ships.
// 000136 is the boot's place just before the first, the settings memory read (000104).
constexpr uint32_t kSettingsRead = 0x000136;

// --- what the game is doing ---

// The step (word at the first of the work RAM; found by logging it through the board's start, the show and a game): 0 the
// board's start, 1 the show's other scenes (and the end of a game), 2 a credit in, waiting for Start (in the show: a
// demonstration or the arms explained), 3 a game played, 4 the continue, 5 the game over, 6 the ending, 7 its end, 8 the title
constexpr uint32_t kStep = At(-0x8000);
enum : uint16_t {
    kStepStart = 0,
    kStepShow = 1,
    kStepCredit = 2,
    kStepPlay = 3,
    kStepContinue = 4,
    kStepOver = 5,
    kStepEnding = 6,
    kStepEndingOver = 7,
    kStepTitle = 8,
};
// The stage (word, 1 the first of seven): 0071DE puts 1 there as a game begins, 08F120 counts it on at a stage's end (8:
// the ending); in the show it is a scene's (kStageStory and the others) or a demonstration's stage
constexpr uint32_t kStage = At(0xA0);
constexpr int kStages = 7;
// (007AF6 the story, 007BE8 the arms explained; the title is 0B or 0C by the region, 007B60)
constexpr uint16_t kStageStory = 9, kStageArms = 0x0A;
// 0071E4: just after a game's start has put 1 in the stage
constexpr uint32_t kGameBegins = 0x0071E4;
// A boss is being fought (byte): each boss sets it as it asks for its music (020E58, 027A06, 028EFA, 01F148 the last), and
// it is cleared as the boss is beaten (01FC02) and as a stage is set up (00CA2A); 07F54A plays the boss's music again by it
constexpr uint32_t kBossOn = At(-0x473A);
// The show is on (byte): 1 from the board's start, 0 once a game is begun (007F84)
constexpr uint32_t kShow = At(-0x7D26);
// The letters' pool (word: where its free ones are listed): 00778C sets it up for every scene, and the high scores alone run
// with it cleared (007D50); the logos, in the same step, have it (dumps of both, in three rounds of the show)
constexpr uint32_t kLetters = At(-0x5FFC);

// --- the players ---

constexpr int kPlayers = 2;
// The players' records (player 1's found by moving the ship and comparing dumps; player 2's is 5D0 on). In each:
//   +00 byte: the player's own step (the table at 008344): 0E in play; 04 going to the continue, 08 a name entered,
//       12 flying out of a cleared stage; below 0E not in play
//   +01 byte: drawn (it goes off and on while the ship is out of harm)
//   +04 byte: the ship's step (the table at 06389A): 0 coming in, 2 flown, 4 blown up, 6 the wait after; +05 its part
//   +08 word: across, +0C word: down
//   +12, +14 words: its box's left and top edges from there, +16, +18 its width and height
//   +1A byte: which player (0, 1)
//   +5E byte: the arm's angle
//   +6A byte: the weapon on the arm: 1 the energy ball, 2 the hammer, 3 the laser sword, 4 the wheel (read as the show
//       explains each)
//   +78 byte: frames left out of harm (0639E2: B4 as a ship comes in)
//   +8A byte: 1 once the shot button has been held long enough for the arm's blow (064716)
//   +1E8 long: the score, BCD (00B6BA adds to player 1's, 00B6CC to player 2's)
// and the arm's own record 200 in: its level at +50, 1 to 5 (the panel's ARM-LV, 08FC06; 064218 takes two as a ship is lost)
constexpr uint32_t kPlayer1 = 0xFF8702, kPlayerSize = 0x5D0;
inline uint32_t Player(int n) {
    return kPlayer1 + kPlayerSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kPlayerStep = 0x00, kShipStep = 0x04, kShipPart = 0x05, kWeapon = 0x6A, kSafe = 0x78, kCharged = 0x8A,
                   kScore = 0x1E8, kArmLevel = 0x250;
constexpr uint8_t kInPlay = 0x0E, kClearing = 0x12;
constexpr uint8_t kShipFlown = 2;
constexpr int kMostArm = 5;
constexpr int kWeapons = 4;
// 063B0E: a ship (A6) comes in, its weapon about to be read to make its arm (1 at a game's start: 00883C)
constexpr uint32_t kWeaponRead = 0x063B0E;
// What has been picked up towards the arm's next level, and how much it takes (bytes: the panel's POW, both players' own)
constexpr uint32_t kPow = At(-0x46AC), kPowNext = At(-0x46A8);
// Where the panel has a player's level (scroll screen 1, three cells down its column of the tile map, 80 bytes apart: 08FC10
// writes a digit, 08FC1A the word MAX; the blank after the digit is the panel's own)
constexpr uint32_t kArmCell1 = 0x910870, kArmCell2 = 0x911370, kArmCellSize = 0x80;
constexpr uint16_t kArmCellColour = 0x1E, kArmBlank = 0x0C68, kArmBlankColour = 0x01;
// Ships left besides the one in play (byte a player): set as a game begins (0638C8), one taken as a ship is lost (06435E,
// 0643A2), one more at each extend (00C1E4)
constexpr uint32_t kShips = At(0x75F2);
// 0641E4: a ship (A6) hit, whichever way: its step is 4. The game has a switch of its makers' there (bit 2 of 8040B1, which
// only their boards have) that puts it back to being flown, at 0641EE.
constexpr uint32_t kShipHit = 0x0641E4, kShipUnhurt = 0x0641EE;

// --- what can hit them ---

// Every object's first words are as a player's: +00 byte in use (bit 7: it can be hit), +01 byte drawn, +08, +0C its place,
// +12 to +18 its box, +24 word its strength, and +26 word its frame: a byte for it in the table 0E0018 points at is a second
// box (none: 0) in the table 0E001C points at, four words: left, width, top, height. The test (010C16)
// is of one box against the other, edges and all.
constexpr uint32_t kInUse = 0x00, kDrawn = 0x01, kPlaceAcross = 0x08, kPlaceDown = 0x0C, kBoxLeft = 0x12, kBoxTop = 0x14, kBoxWidth = 0x16,
                   kBoxHeight = 0x18, kStrength = 0x24, kFrame = 0x26;
constexpr uint32_t kSecondBoxOf = 0x0E0018, kSecondBoxes = 0x0E001C;
// Where a player's weapon (A4) takes its strength (D0) from an object's (A6): player 1's arm, player 2's, their shots; below
// 0 the object is destroyed
constexpr uint32_t kArmHits1 = 0x010A22, kArmHits2 = 0x010A68, kShotHits = 0x010ABC;
// The game's own sweep of the picture (byte): while it is 1 every object tested loses strength, whatever touches it, and the
// ships are not tested (01090A). A ship coming in sets it (063A02) and clears it once in (063B5A), and an item sets it for a
// moment (0885E0). A big enemy (01080E's test) is left with 1: 0107FE and 01081A put it there, and 010886 destroys it instead.
constexpr uint32_t kSweep = At(-0x5DEE);
constexpr uint32_t kSweepSpares1 = 0x0107FE, kSweepSpares2 = 0x01081A, kSweepDestroys = 0x010886;
// The big enemies: 20 of 80 bytes from A5+5DA2 (01EECA runs them), +02 byte the kind, +04 byte the step, +3B byte the part.
// Stage 6's machine of scrap (kind 7, 02FBF2) comes together from pieces in its step 0, counting them in (+71): it waits
// for ever for a piece destroyed on its way.
constexpr uint32_t kBigPool = At(0x5DA2), kBigSize = 0x80, kKind = 0x02, kStepOf = 0x04, kPartOf = 0x3B;
constexpr int kBigCount = 0x20;
constexpr uint8_t kKindScrap = 7;
// Points (D1, BCD) are about to be added to player 1's score, and player 2's; 00B6EE is the routine's return
constexpr uint32_t kPoints1 = 0x00B6BA, kPoints2 = 0x00B6CC, kPointsOver = 0x00B6EE;
// The places where an object (A6) begins its test of the two ships (by what else it was tested against)
constexpr uint32_t kShipTest1 = 0x010954, kShipTest2 = 0x010B8A, kShipTest3 = 0x010D5E, kShipTest4 = 0x010E88;
// The objects are in pools: the enemies' shots are 30 of 60 bytes from A5+36A2 (07779E runs them)
constexpr uint32_t kShotPool = At(0x36A2), kShotPoolEnd = kShotPool + 0x30 * 0x60;
// The picture's corner in the game's places
constexpr int kPictureLeft = 64, kPictureTop = 16;

} // namespace cps2recomp::ecofghtr
