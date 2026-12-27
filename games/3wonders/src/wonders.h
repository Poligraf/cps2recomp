// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Three Wonders: the names of what the port uses of the game (see PROGRESS.md): addresses of the ROM set 3wonders' program and of its
// RAM. The three games of the board, Midnight Wanderers, Chariot and Don't Pull, are one program: what is said of no game in
// particular is all three's.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp {
namespace wonders {

// The program keeps its variables on both sides of FF8000 (A5)
constexpr uint32_t At(int32_t offset) {
    return static_cast<uint32_t>(0xFF8000 + offset);
}

enum { kWanderers, kChariot, kDontPull, kGames }; // (as the program numbers them)

// --- the board and the parts of the program ---

constexpr uint32_t kCredits = At(-0x72A8);   // (word)
constexpr uint32_t kGameOn = At(-0x727C);    // 1: a game (0: the show)
constexpr uint32_t kChoice = At(-0x70F3);    // the cursor on the choice of a game,
constexpr uint32_t kChoiceStep = At(-0x72EE); //   and the choice's own steps; then a game's: 4 a stage begins, 8 played, C over
constexpr uint16_t kStepPlay = 8;
constexpr uint32_t kGame = At(-0x7222);      // which game is on
constexpr uint32_t kStage = At(-0x7237);     // its stage, from 0 (not Don't Pull's:
constexpr uint32_t kRound = At(-0x71AC);     //   its round is here)
constexpr uint32_t kSecondHalf = At(-0x7194); // (1: its rounds 17 to 32, which are played otherwise)
constexpr int kHalf = 16;
constexpr uint32_t kLives = At(-0x7219);     // left, a byte each player
constexpr uint32_t kScore = At(-0x722E);     // player 1's (eight decimal digits)
constexpr uint32_t kPlayersIn = At(-0x727F); // a bit each
constexpr uint32_t kRoundClock = At(-0x6FD2); // (Don't Pull's: what is gone of its second)
constexpr uint32_t kStageClock = At(-0x6FF3); // (Midnight Wanderers': what is left of its second, in frames)
constexpr uint8_t kStageSecond = 60;

// --- where the program is changed ---

constexpr uint32_t kTestMode = 0x006D28; // the switches are read (each frame): the last is the test mode, whose players nothing harms
constexpr uint32_t kShowOpening = 0x006DB0, kShowDemo = 0x007468, kShowRanking = 0x007868; // the show's parts, over and over
constexpr uint32_t kColoursPut = 0x00652C; // a routine: the colours of a game's stage
constexpr uint32_t kChoiceBegins = 0x004072, kChosen = 0x0044D6; // the choice of a game: a coin is in; one is chosen
constexpr uint32_t kWanderersSet = 0x00511A, kChariotSet = 0x02A890, kDontPullSet = 0x00540E; // a game is set up, and at its first stage
// The turns of a stage's things, after its scenery's, and where they are over
constexpr uint32_t kWanderersScript = 0x00C8F2, kWanderersPlayers = 0x00C8F8, kWanderersOthers = 0x00C8FE, kWanderersTurned = 0x00C93E;
constexpr uint32_t kChariotTurns = 0x02AB56, kChariotOthers = 0x02AB62, kChariotTurned = 0x02ABB6;
constexpr uint32_t kDontPullTurns = 0x005528, kDontPullTurned = 0x00554E; // (its players have had theirs)
constexpr uint32_t kDontPullOver = 0x00555C, kDontPullGoesOn = 0x005578;  // whether its round is over
constexpr uint32_t kSceneryMoves = 0x0088EA; // Midnight Wanderers' camera follows its players
constexpr uint32_t kChariotLost = 0x02C404, kChariotGoesOn = 0x02C43E; // a player of Chariot's is lost, or not
// The hit tests: Midnight Wanderers', Chariot's (what the players, their shots and their tails touch, and its largest enemies' shapes)
// and Don't Pull's (A0 a player beside A1 an enemy; A0 what an enemy throws near A1 a player, D1 across and D0 how near)
constexpr uint32_t kTouching = 0x06D3F4, kTouched = 0x06D422;
constexpr uint32_t kByPlayers = 0x0614C8, kByShots = 0x06153A, kByTails = 0x06169E, kByShape = 0x0615CA;
constexpr uint32_t kBeside = 0x07A2F4, kNear = 0x07A8D8;
// The players are drawn, in each game, and the lists of what is to be
constexpr uint32_t kWanderersDrawn = 0x06ECD8, kWanderersDraws = 0x06EBCE;
constexpr uint32_t kChariotDrawn = 0x06F61C, kChariotDraws = 0x06F526, kTailDrawn = 0x06F824;
constexpr uint32_t kDontPullDrawn = 0x044DF6, kDontPullPlayer2 = 0x044E08, kDontPullDraws = 0x044AF8;

// --- the camera ---

constexpr uint32_t kCamera = At(-0x6CA6);
constexpr uint32_t kSpeedX = 0x48, kSpeedY = 0x4C, kByItself = 0x64; // (it goes at its own speed: longs)

// --- what is on a stage: records of one shape ---

constexpr uint32_t kPlayers = At(-0x6846), kPlayerSize = 0xA0;
constexpr uint32_t kThere = 0, kSeen = 1; // (1, or 81: nothing touches it)
constexpr uint32_t kColours = 0xA;        // 80 and which set, in place of its pictures' own
constexpr uint32_t kMirrored = 0xB;
constexpr uint32_t kBodyBox = 0xE, kOtherBoxes = 0xF; // which of its boxes
constexpr uint32_t kHarmTaken = 0x1A;
constexpr uint32_t kOnStage = 0x1E;       // 0: its place is in the picture, not on the stage
constexpr uint32_t kX = 0x20, kY = 0x24;  // (up from the bottom)
constexpr uint32_t kPicture = 0x28;
constexpr uint32_t kBoxes = 0x34;         // its boxes: across, half how wide, up, half how high (signed bytes); Chariot's one, here: words
constexpr uint32_t kTestedFor = 0x38;     // which tests are asked of it, a bit each
constexpr uint32_t kLook = 0x3E;          // which of a picture's looks (0: the first)
constexpr int kFloorLine = 240;           // the picture's line where the camera's place is
constexpr uint32_t kKind = 2;             // (a player's: 0 player 1's, 1 player 2's, and 2 more while dying)
// (Chariot's players: how long the tail is, and the wings)
constexpr uint32_t kTail = 0x80, kWings = 0x88, kTailParts = 0x82;
constexpr uint32_t kTails = At(-0x4E06), kTailMost = 7;   // the tails' parts, player 1's and player 2's
constexpr uint32_t kShots = At(-0x6706), kShotsMost = 40; // their shots, 20 each
constexpr uint32_t kShapeAcross = At(0x7400), kShape = At(0x7402);

} // namespace wonders
} // namespace cps2recomp
