// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Forgotten Worlds (forgottn, World, the newer set): names for what is known of the game's memory, with how each was found
// (PROGRESS.md has more). The game's base register A5 is FF8000. It runs 16 tasks (the records at FF8000, 10 bytes each; the
// kernel at 00070E): 00215E the show, 001E78 the title with a credit in, 0034B0 a game, 01351A who joins it, 0138FC its end.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::forgottn {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// The switches are read by frame 60 and the show has begun by this one (its warning is on screen from frame 270)
constexpr uint32_t kBootFrames = 120;

// Credits (word, 9 at the most: 0020C4), and the switches of bank B as they are read, inverted: its bit 5 has a new game take two
// credits (001F52)
constexpr uint32_t kCredits = At(0x3262);
constexpr uint32_t kSwitchesB = At(0x327F);
constexpr uint8_t kTwoToStart = 0x20;

// --- what the game is doing ---

// Somebody has paid (byte): set as a credit brings up the title (00200A), 0 again at a game's end (013944). The title's own task
// (its state, a byte: 0 when there is none) ends once Start is taken and the opening scene is over: then a game is on.
constexpr uint32_t kPaid = At(0x328C), kTitleTask = At(0xE0);
inline bool GameOn() {
    return Ram8(kPaid) != 0 && Ram8(kTitleTask) == 0;
}
// Who plays (byte: 1 player 1, 2 player 2, 3 both), until his time to go on is over
constexpr uint32_t kPlayersIn = At(0x3289);
// The game's step (word; 0034E8's table): 0 and 2 it is set up, 4 a stage is played, 6 a stage's end and the next one's start, 8
// to C the shop
constexpr uint32_t kStep = At(0x3200);
constexpr uint16_t kStepPlay = 4, kStepShop = 8;
// The stage (byte, 0 to 8), and 00352A, a block past where a new game's is set to 0
constexpr uint32_t kStage = At(0x32B2), kGameSet = 0x00352A;
constexpr int kStages = 9;
// The show's step (word: 0 it starts, 2 it goes round) and its part's (0021C8's table: 0 the title, 2 the first demonstrations and
// 4 the later ones, each to its end)
constexpr uint32_t kShow = At(0x320A), kShowPart = At(0x320E);

// --- the players and everything else: objects of one shape, 50 bytes ---

constexpr int kPlayers = 2;
constexpr uint32_t Player(int n) {
    return At(0x3342 + 0x50 * n);
}
constexpr uint32_t kState = 0x00;        // byte: 0 not there, 1 there, 2 out of harm for a while (hit), 3 lost
constexpr uint32_t kX = 0x06, kY = 0x0A; // words, up is more
constexpr uint32_t kKind = 0x1F;         // byte: a player's number, an enemy's kind
constexpr uint32_t kAim = 0x28;          // word: where he aims (008B28 adds what his dial was turned by): a turn is kTurn, drawn in 32 steps
constexpr int kTurn = 0x800;             // (0 is to the right, and it goes round clockwise)
constexpr uint32_t kStrength = 0x3A;     // byte: what an enemy has left
// An object is drawn at its x across, and at kFloorLine - its y down
constexpr int kFloorLine = 240;

// A player's own record: how many bars his vitality has at the most (byte, 7 to start with), and what is left of it, eight a
// bar (byte; a hit takes 10, 013C32), and what the panel shows of it
constexpr uint32_t Record(int n) {
    return At(0x102E + 0x20 * n);
}
constexpr uint32_t kBars = 0x06, kVitality = 0x07, kVitalityShown = 0x08;
constexpr int kBar = 8;

// Player 1's satellite (an object too; its state 0: none)
constexpr uint32_t kSatellite = At(0x4EE2);

// The scores and the zenny (BCD longs, one after the other)
constexpr uint32_t kScore = At(0x32B6);
constexpr uint32_t kZenny = At(0x6192);

// --- the hit tests ---

// 00672C: an object (A0) against the players: each is a point. Its box is by its kind in the table at 00677A (words: how far
// right of its x the box ends, how wide it is, and the same up): the player is hit when his x and y are inside.
constexpr uint32_t kTouchTest = 0x00672C, kTouchBoxes = 0x00677A;
// 006CBA: an enemy (A0) against the players' shots, points too, with the boxes at 006D00
constexpr uint32_t kShotTest = 0x006CBA;
constexpr int kKinds = 0xA0;
// The enemies' objects, in two lots (38 and 28), one after the other; and their shots'
constexpr uint32_t kObjectSize = 0x50;
constexpr uint32_t kEnemies = At(0x3A42), kEnemyCount = 66;
constexpr uint32_t kEnemyShots = At(0x4F82), kEnemyShotsEnd = At(0x5982);

// 000D0A: a request (D0's low byte) is put in the queue for the sound program
constexpr uint32_t kSoundAsked = 0x000D0A;

inline uint32_t FromBcd(uint32_t bcd) {
    uint32_t value = 0;
    for (int shift = 28; shift >= 0; shift -= 4) {
        value = value * 10 + ((bcd >> shift) & 0xF);
    }
    return value;
}

} // namespace cps2recomp::forgottn
