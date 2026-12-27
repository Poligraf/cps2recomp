// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// U.N. Squadron: where the game keeps what the port's sources read and change (PROGRESS.md says how each was found).
#pragma once

#include "game.h"
#include "lift.h"

#include <cstdint>

namespace cps2recomp::unsquad {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// The memory test is over and the show is on by this frame (a Start is taken from then on)
constexpr uint32_t kBootFrames = 330;

// Credits (byte, 9 at the most: 001A68)
constexpr uint32_t kCredits = At(-0x7002);

// --- what the game is doing ---

// A game is on (byte: 0 in the show, its demonstrations too)
constexpr uint32_t kGameOn = At(-0x6F2C);
inline bool GameOn() {
    return Ram8(kGameOn) != 0;
}
// The game's step (byte; 001CDA's table), and the step's own
constexpr uint32_t kStep = At(-0x6F34), kPart = At(-0x6F33);
enum : uint8_t { kStepPilots = 0x08, kStepShop = 0x10, kStepPlay = 0x14 };
constexpr uint8_t kPilotsChoosing = 2;
// The mission (byte): 0 to 9 the ten in order, 10 the special one, which the Japanese game plays once,
// after the third, fourth or fifth, and the USA one has and never plays; and the one it came after (byte: 004DEA)
constexpr uint32_t kMission = At(-0x6F28), kSpecialAfter = At(-0x6F21);
constexpr int kMissions = 11, kSpecial = 10;
// The panel is shown (byte): in a mission or in the shop, and in the show's demonstrations
constexpr uint32_t kPanel = At(-0x6F25);
// 001CFE: a game begins (its first step), once
constexpr uint32_t kGameBegins = 0x001CFE;
// 004E30: a mission is over, and the one after it is looked up
constexpr uint32_t kNextMission = 0x004E30;
// The shop's clock: the frames to its next second and the seconds left (words: 004440)
constexpr uint32_t kShopFrames = At(0x6008), kShopSeconds = At(0x600A);

// --- the players, and everything else: objects of one shape ---

constexpr int kPlayers = 2;
constexpr uint32_t Player(int n) {
    return At(-0x6A60 + 0x80 * n);
}
constexpr uint32_t kThere = 0x00, kSeen = 0x01;   // bytes
constexpr uint32_t kPilot = 0x03;                 // byte: 0 Shin, 1 Mickey, 2 Greg (its high half set once chosen)
constexpr uint32_t kDoing = 0x04, kDoingPart = 0x05; // bytes; a pilot in the choice of pilots: 2 he chooses. In play: 4 he flies
constexpr uint32_t kX = 0x08, kY = 0x0C;          // words, up is more
constexpr uint32_t kFrame = 0x18;                 // long: the frame shown
constexpr uint32_t kBox = 0x21;                   // byte: its box
constexpr uint32_t kSafe = 0x23;                  // byte, a player's: frames he cannot be hit (its top bit: for good); else kAgainst
constexpr uint32_t kOwnColours = 0x24;            // byte: its colours are its own (the next byte), not its frame's
constexpr uint32_t kStrength = 0x2C;              // word: a player's vitality, what an enemy has left
constexpr uint32_t kLevel = 0x33;                 // byte: the gun's level, 0 to 6
constexpr int kTopLevel = 6;
constexpr uint32_t kLevelToShow = At(-0x6BB6);    // byte a player: how many more times the panel draws his level (0030F8)
constexpr uint32_t kTanks = 0x36;                 // byte: 3, and one more for each belly tank: sixteen of vitality each
constexpr uint32_t kWeapon = 0x41, kWeaponLeft = 0x42;  // byte, the special weapon (0: none); word, how many are left
constexpr uint32_t kMoney = 0x68, kScore = 0x70;  // eight digits each, a byte a digit (the panel adds a 0)
constexpr int kBar = 8;                           // (of the vitality, as the panel's gauge has it)
// An object is drawn at its x across, and at kFloorLine - its y down
constexpr int kFloorLine = 240;

inline uint32_t Digits(uint32_t at) {
    uint32_t value = 0;
    for (uint32_t n = 0; n < 8; n++) {
        value = value * 10 + (Ram8(at + n) & 0xF);
    }
    return value * 10;
}
// He flies, his start over
inline bool Flies(int n) {
    return Ram8(Player(n) + kThere) != 0 && Ram8(Player(n) + kDoing) == 2 && Ram8(Player(n) + kDoingPart) == 4;
}
inline void SetLevel(int n, int level) {
    SetRam8(Player(n) + kLevel, static_cast<uint8_t>(level));
    SetRam8(kLevelToShow + static_cast<uint32_t>(n), 2);
}
inline int FullVitality(int n) {
    return (Ram8(Player(n) + kTanks) + 1) * 2 * kBar;
}

// --- the hit tests ---

// 006CA6: something (A0; its byte 23 says what it is tested against: 1 the players' shots, 2 the players) is tested. A
// box (kBox) is four words at 0112D6: its middle from the object's x, half its width, and the same up.
constexpr uint32_t kTest = 0x006CA6, kBoxes = 0x0112D6;
constexpr uint32_t kAgainst = 0x23;
constexpr uint8_t kByShots = 1, kByPlayers = 2;
// A shot (A3) has hit an enemy (A0): what each has left is taken from the other, in one of four ways, by the shot
constexpr uint32_t kHitBoth = 0x006DC0, kHitSpends = 0x006DF2, kHitOnce = 0x006E24, kHitThrough = 0x006E40;

// 000A5E: a request (D0) is put in the queue for the sound program
constexpr uint32_t kSoundAsked = 0x000A5E;

} // namespace cps2recomp::unsquad
