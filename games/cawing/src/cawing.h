// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Carrier Air Wing: where the game keeps what the port's sources read and change (PROGRESS.md says how each was found).
#pragma once

#include "game.h"
#include "lift.h"

#include <cstdint>

namespace cps2recomp::cawing {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// The memory test is over and the show is on by this frame (a Start is taken from then on)
constexpr uint32_t kBootFrames = 940;

// Credits (byte, decimal), and the board's free play (byte), which takes a Start with none
constexpr uint32_t kCredits = At(0x2AB), kFreePlay = At(0x2AD);

// --- what the game is doing ---

// Who plays (byte: a bit each), and the show, its demonstrations too (byte: 1)
constexpr uint32_t kWhoPlays = At(0x2AE), kShow = At(0x2A6);
inline bool GameOn() {
    return Ram8(kWhoPlays) != 0 && Ram8(kShow) == 0;
}
// The show's part (word), in a game 2 once it is set up; a game's phase and the phase's step (words)
constexpr uint32_t kPart = At(0x00), kPhase = At(0x04), kStep = At(0x08);
constexpr uint16_t kShowDemonstration = 12, kPartGame = 2;
enum : uint16_t { kPhaseHangar = 0, kPhaseMission = 2, kPhaseCompleted = 4, kPhaseEnding = 6 };
enum : uint16_t { kHangarPilots = 0, kHangarOrders = 2, kHangarWeapons = 4 };
constexpr uint16_t kMissionPlayed = 2; // (4: its boss is beaten)
// The hangar's clocks, of the choice of plane and of the weapons: the seconds (word, decimal) and the frames to the next one (word)
constexpr uint32_t kSeconds = At(0x0A), kSecondFrames = At(-0x7582);
constexpr uint32_t kPlaneAimed = At(0x12); // byte: the plane player 1 has his mark on
// The mission (word): 0 to 9
constexpr uint32_t kMission = At(0x500);
constexpr int kMissions = 10;
// 003ACE: a game begins at mission D0
constexpr uint32_t kGameBegins = 0x003ACE;

// --- the players, and everything else: objects of one shape ---

constexpr int kPlayers = 2;
constexpr uint32_t Player(int n) {
    return At(0x300 + 0x100 * n);
}
constexpr uint32_t kThere = 0x00, kSeen = 0x01; // bytes
constexpr uint32_t kEntered = 0x02;             // word, a player's in a mission: 0 until he is set up there, his tank filled
constexpr uint32_t kX = 0x06, kY = 0x0A;        // words, up is more
constexpr uint32_t kOwnColours = 0x12;          // byte: its colours are its own (the word at 10), not its frame's
constexpr uint32_t kFrame = 0x14;               // long: the step of an animation it is at, which is its frame
constexpr uint32_t kStrength = 0x2A;            // word: what an enemy has left
constexpr uint32_t kPlays = 0x80, kDoing = 0x82; // bytes: 2 and 6 once in the game
constexpr uint32_t kFuelMost = 0x8A, kFuel = 0x8C; // words: a tank of 40, 50 or 60
constexpr uint32_t kPlane = 0x99;               // byte: 0 the F-14, 1 the F/A-18, 2 the A-6
constexpr uint32_t kScore = 0xA8;               // long, decimal
constexpr uint32_t kLevel = 0xB0, kMoney = 0xB2; // byte, 0 to 5: the gun's; long, decimal
constexpr uint32_t kShots = 0xBA;               // word, decimal: how many the special weapon has left
constexpr uint32_t kPow = 0xC6;                 // byte: the POW taken, which raise the level
constexpr int kTopLevel = 5;
constexpr int kBar = 8;                         // (of the fuel, as the panel's gauge has it)
// An object is drawn at its x across, and at kFloorLine - its y down
constexpr int kFloorLine = 240;

inline uint32_t Decimal(uint32_t digits) {
    uint32_t value = 0;
    for (int shift = 28; shift >= 0; shift -= 4) {
        value = value * 10 + (digits >> shift & 0xF);
    }
    return value;
}
// He flies in a mission
inline bool Flies(int n) {
    return Ram8(Player(n) + kThere) != 0 && Ram8(Player(n) + kPlays) == 2 && Ram8(Player(n) + kDoing) == 6;
}

// The board's own switch for a player nothing hurts, whose fuel does not go down either (byte): the interrupt makes it anew every
// frame, from the test buttons a board has not, and goes on at kInterruptGoesOn
constexpr uint32_t kUnhurt = At(0x2B3), kInterruptGoesOn = 0x000B1C;

// --- the hit tests ---

// A box is four words, by a number in the frame (kFrameBox): from the thing's place, how far to the left it begins, how wide it is, and
// the same down and up. A thing (A2) is tested against the players' shots (kTestBody) or the players (the other three), each test with
// boxes of its own. A player's is his plane's, a larger one with a shield
constexpr uint32_t kFrameBox = 7;
constexpr uint32_t kTestBody = 0x04C632, kTestShot = 0x04C648, kTestTouch = 0x04C65E, kTestTouch2 = 0x04C674;
constexpr uint32_t kBodies = 0x06DC1E, kShotBoxes = 0x06D9BE, kTouchBoxes = 0x06DEBE, kTouch2Boxes = 0x06DB76;
constexpr uint32_t kPlaneBox = 0x04C5FC, kShieldBox = 0x04C604, kShield = 0xC4; // (word, a player's: 0, none)
// A shot has hit something, and what it takes is about to be taken: an enemy (A2); one with two parts (the first one's strength is
// kPart1, and it is the first that is hit when D0 is past the half of D1); a boss of many parts (kManyStrength); a missile (A6)
constexpr uint32_t kHit = 0x04C8BC, kHitParts = 0x04C93E, kHitPart2 = 0x04C962, kHitPart2Too = 0x04CA6E, kHitPartsToo = 0x04CA44,
                   kHitMany = 0x04CCCC, kHitMissile = 0x04D0A8;
constexpr uint32_t kPart1 = 0x76, kManyStrength = At(0x528);
// 006B0C: a request (D0) is put in the queue for the sound program, if the show's sound is on
constexpr uint32_t kSoundAsked = 0x006B0C;

} // namespace cps2recomp::cawing
