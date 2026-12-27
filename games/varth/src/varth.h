// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Varth: where the game keeps what the port's sources read and change (PROGRESS.md says how each was found). The picture is a
// vertical monitor's on its side: across the monitor is down the board's lines, and up the monitor is along them.
#pragma once

#include "game.h"
#include "lift.h"

#include <cstdint>

namespace cps2recomp::varth {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// The memory test and the warning are over and the show is on by this frame (a Start is taken from then on)
constexpr uint32_t kBootFrames = 740;

// Credits (byte, BCD: 008DD6)
constexpr uint32_t kCredits = At(0x2AB);

// --- what the game is doing ---

// The show is on (byte: 1, its demonstrations too), and 0 from a Start taken to the game over
constexpr uint32_t kShow = At(0x2A6);
// Who has begun the game (bits: 1 player 1, 2 player 2)
constexpr uint32_t kPlayersIn = At(0x2AE);
inline bool GameOn() {
    return Ram8(kShow) == 0 && Ram8(kPlayersIn) != 0;
}
// The game's step (word; 00C440's table: 2 it goes on), its part (word; 00C480's: 0 the choice of pods, 2 the areas, then the ending
// and the names), and an area's step (word; 00C49C's: 0 it is set up, 2 it is played, 4 it is over, 6 everybody is down)
constexpr uint32_t kStep = At(0x00), kPart = At(0x04), kAreaStep = At(0x08);
constexpr uint16_t kGoesOn = 2, kPartPods = 0, kPartAreas = 2, kAreaPlayed = 2;
// The choice of pods (part 0, step 2): what each player points at (bytes: 0 smart, 1 fixed; 80: chosen)
constexpr uint16_t kPodsChosen = 2;
constexpr uint32_t kPointsAt = At(-0x750E);
// The area (word, from 0), and 00C464: a game begins, its area just set to 0
constexpr uint32_t kArea = At(0x500), kGameBegins = 0x00C464;
constexpr int kAreas = 30; // (30 more is the last battle, which only area 30 leads to)

// --- the players, and everything else: objects of one shape ---

constexpr int kPlayers = 2;
constexpr uint32_t Player(int n) {
    return At(0x300 + 0x100 * n);
}
constexpr uint32_t kThere = 0x00;                    // byte: 0 not there, 1 there, FF it is falling
constexpr uint32_t kKind = 0x02;                     // byte: which kind of its list's it is
constexpr uint32_t kDoing = 0x04;                    // byte, a plane's: 0 it comes, 2 it flies
constexpr uint32_t kX = 0x08, kY = 0x0C;             // words: across the monitor, and up it, in the area
constexpr uint32_t kFrame = 0x14;                    // long: the frame shown
constexpr uint32_t kOwnColours = 0x1E;               // byte: its colours are its own (+1C), not its frame's
constexpr uint32_t kFlame = 0x60;                    // long: a plane's exhaust, a frame too
// A player's own, from the plane's +80
constexpr uint32_t kScore = 0x90;                    // BCD long
constexpr uint32_t kLives = 0xA4;                    // byte, BCD, with the plane that flies
constexpr uint32_t kPower = 0xB0;                    // word: the gun's level, 0 to 7
constexpr uint32_t kBombs = 0xB3;                    // byte: 5 at the most
constexpr int kTopPower = 7, kMostBombs = 5;

// What the panel shows of a player (A6): 09338C the bombs, 09323C the planes, 093300 the gun's level
constexpr uint32_t kDrawBombs = 0x09338C, kDrawLives = 0x09323C, kDrawPower = 0x093300;
// 01016A: the planes have their turn
constexpr uint32_t kPlanesTurn = 0x01016A;

// The camera (words): where the picture begins, across and up. An object is drawn at its place from there: up the monitor is
// along the board's lines, and across it is down them, the first line shown being the sixteenth
constexpr uint32_t kCameraX = At(0x2BA), kCameraY = At(0x2BC);
constexpr int kFirstLine = 16;

// The game's rank, which grows with the time and what is picked up (word, 0 to 15)
constexpr uint32_t kRank = At(0x502);

// --- the hit tests ---

// 081876: everything is tested. The lists it goes through: how many (byte) and where the list is (word, of words: the objects). An
// object is tested by its kind, in a table of bytes for each lot: FF never, else which routine
constexpr uint32_t kTests = 0x081876;
struct Lot {
    uint32_t count, list, table;
    uint8_t twoBoxes; // the routine for an object of two boxes
    bool shots;
};
constexpr Lot kLots[] = {
    {At(0x1F46), At(0x1F6C), 0x081BFA, 8, true},  {At(0x1F47), At(0x1F6E), 0x081BFA, 8, true},
    {At(0x1F40), At(0x1F60), 0x081DE8, 4, false}, {At(0x1F41), At(0x1F62), 0x081DE8, 4, false}, {At(0x7FCC), At(0x7FCE), 0x081DE8, 4, false},
    {At(0x1F49), At(0x1F72), 0x081FC6, 8, false}, {At(0x1F4A), At(0x1F74), 0x081FC6, 8, false},
};
// What the planes' shots are tested against: the lists above that are not shots, and the ones on the ground
struct Targets {
    uint32_t count, list;
};
constexpr Targets kTargets[] = {
    {At(0x1F40), At(0x1F60)}, {At(0x1F41), At(0x1F62)}, {At(0x7FCC), At(0x7FCE)}, {At(0x1F43), At(0x1F66)}, {At(0x1F44), At(0x1F68)},
    {At(0x1F49), At(0x1F72)}, {At(0x1F4A), At(0x1F74)}, {At(0x1F4C), At(0x1F78)}, {At(0x1F4D), At(0x1F7A)},
};
constexpr uint32_t kStrength = 0x24; // word: what a shot takes from
// A box is by the byte 5 of the frame shown: four words, where it begins up from the object's place,
// how far it goes, and the same across.
// The planes have a table of their own, and so have the objects of two boxes
constexpr uint32_t kBoxes = 0x08F246, kPlaneBoxes = 0x0826D6, kTwoBoxes = 0x08F6E6;
// 0828A2: a plane (A6) has been hit, and is lost if nothing saves it. 01123A: it is tested against the ground, in the areas that have walls
constexpr uint32_t kPlaneHit = 0x0828A2, kGroundTest = 0x01123A;

// The bosses' own list of objects (0164F4), and the two kinds in it that are none: a part of area 4's, and what ends an area
constexpr uint32_t kBosses = At(0x5C8E), kBossSize = 0x80, kBossMost = 4;
constexpr uint8_t kBossPart = 0x08, kAreaEnd = 0x0C;
// The areas that have a boss, a bit each: 1, 4, 7, 11, 15, 19, 21 to 25, 29 and 30
constexpr uint32_t kHaveBoss = 0x31F44449;
inline bool HasBoss(int area) {
    return (kHaveBoss >> area & 1) != 0;
}
// 00C6F4: an area is over, and the next is counted
constexpr uint32_t kNextArea = 0x00C6F4;

// A routine of the game's (its player or object in A6, a number in D0) run on the port's account: the 68000 is as it was, and no
// time has gone by
inline void OnTheSide(M68K &c, uint32_t routine, uint32_t a6, uint32_t d0 = 0) {
    const M68K::Kept kept = c.Keep();
    const uint64_t cycles = c.cycles;
    const uint32_t pc = c.pc;
    c.a[6] = a6;
    c.d[0] = d0;
    Call(c, routine);
    c.PutBack(kept);
    c.cycles = cycles;
    c.pc = pc;
}

inline uint32_t FromBcd(uint32_t bcd) {
    uint32_t value = 0;
    for (int shift = 28; shift >= 0; shift -= 4) {
        value = value * 10 + ((bcd >> shift) & 0xF);
    }
    return value;
}
// It flies, its coming over
inline bool Flies(int n) {
    return Ram8(Player(n) + kThere) != 0 && Ram8(Player(n) + kThere) != 0xFF && Ram8(Player(n) + kDoing) == 2;
}

} // namespace cps2recomp::varth
