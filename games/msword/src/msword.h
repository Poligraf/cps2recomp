// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magic Sword (msword, World 900725): names for what is known of the game's memory, with how each was found (PROGRESS.md has more).
// The game's base register A5 is FF8000. It runs its parts as tasks (16 records of 16 bytes from FF8000): 0011EA the show, 001E4E a
// game or a demonstration, 000E8E who starts.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::msword {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// The board's tests are over and its first tasks run by this frame; its warning is on the screen until the title comes, at 732
constexpr uint32_t kBootFrames = 240;
constexpr uint32_t kTitleFrame = 760;

// Credits (word, 9 at the most: 000DBA)
constexpr uint32_t kCredits = At(0x2850);

// --- what the game is doing ---

// A game is on (byte: 1 as Start is taken, 000FD4; 0 again after its game over, 016B44), and not a demonstration
constexpr uint32_t kGameOn = At(0x286A);
// The show's step (word; 001214's table), and which demonstration is next (byte, 0 to 3): 0 it begins again, 2 the title and the
// opening, 4 the wizard's words (before the second and fourth demonstrations), 6 a demonstration, 8 two companions, 10 and 12
// the magic items (after those demonstrations), 12 and 14 the ranking (after the others)
constexpr uint32_t kShowRuns = 0x001208, kShowStep = At(0x2806), kDemonstration = At(0x0E72), kShowWait = At(0x0E73);
enum : uint16_t {
    kShowBegins = 0,
    kShowTitle = 2,
    kShowStory = 4,
    kShowDemonstration = 6,
    kShowCompanions = 8,
    kShowItems = 10,
    kShowRanking = 12
};
// The game's step (word; 001E9C's table): 4 who plays chooses the floor to start at, 6 a floor is set up, 8 it is played, 10 the
// way up to the next, 12 and 14 the game's end
constexpr uint32_t kStep = At(0x2800);
constexpr uint16_t kStepPlay = 8;
// 01752C: the floor to start at is chosen, unless the switches leave that out; 01775C: it has been. 01766E: both players are given what
// they would have by a floor (the companion, his level: 058F4E)
constexpr uint32_t kFloorChoice = 0x01752C, kFloorChosen = 0x01775C, kKitGiven = 0x01766E;
// The floor's place in the game's tables (byte, 0 to 60) and its number as shown (byte, 0 to 50: 0601F0)
constexpr uint32_t kFloor = At(0x28A6), kFloorNumber = At(0x7F25), kFloorNumbers = 0x0601F0;
// The frames to the next step down of the floor's time (byte: 00539A), which is the BCD word at FFFF4A
constexpr uint32_t kTimeFrames = At(0x7F4E);
// The players' scores (BCD longs)
constexpr uint32_t kScore = At(0x2888);

// --- the players ---

// Two records of C0 bytes; 100 each for their companions
constexpr uint32_t kPlayers = At(0x2968), kPlayerSize = 0xC0, kCompanions = At(0x3768), kCompanionSize = 0x100;
constexpr uint32_t kThere = 0x00, kSeen = 0x01, kState = 0x02; // bytes: 1 it is there; it is drawn; its step
constexpr uint32_t kX = 0x06, kY = 0x0A;                       // words, up is more
constexpr uint32_t kFrame = 0x10;                              // long: the frame it shows
constexpr uint32_t kTiles = 0x1A, kShape = 0x1C, kColours = 0x1E; // words: how many tiles, where they go, their attributes
constexpr uint32_t kVitality = 0x24, kVitalityShown = 0x26;    // words: FFFF once it is beaten
constexpr uint32_t kBox = 0x46;                                // word: which box it has (0: none)
constexpr uint32_t kPower = 0x62;                              // byte: the gauge of the sword's magic, 60 full
constexpr uint32_t kKeys = 0x81;                               // three bytes: the keys, 9 of each at the most
// The most vitality there is (word: as the switches have it)
constexpr uint32_t kVitalityMost = At(0x289C);

// --- the hit tests ---

// 002B44: something (A0) against another (A2), each with its box. A box is eight bytes: two words across (a place and a width) and
// two up; the one facing left is after the one facing right
constexpr uint32_t kBoxTest = 0x002B44, kBoxes = 0x05EBA0, kFacing = 0x38;
// Where what is hit loses what the blow takes (D0)
constexpr uint32_t kBlow1 = 0x002C62, kBlow2 = 0x002C92, kBlow3 = 0x002CE6, kBlow4 = 0x002D94, kBlow5 = 0x002E22, kBlow6 = 0x002E70;

// --- the floor's running ---

// 001F24, each frame of a floor: 002086 who comes in, 003EF6 everybody's turn (003F02 the camera's, 003F06 the next), 0027BE the hit
// tests, 003A06 the drawing
constexpr uint32_t kComers = 0x002086, kTurns = 0x003EF6, kCameraTurn = 0x003F02, kAfterCamera = 0x003F06, kHitTests = 0x0027BE;
// The players' turns, their companions', and those of what the companions carry
constexpr uint32_t kPlayersTurn = 0x00840C, kCompanionsTurn = 0x00B50A, kCompanionsArms = 0x00BD26;
// The enemies' turns and those of what they throw or leave, a list each
constexpr uint32_t kEnemyTurns1 = 0x003F32, kEnemyTurns2 = 0x004082, kEnemyTurns3 = 0x0041B2;
// 005E90: whether the other player joins, and the panel's words that ask him to (a task of its own: 005E66)
constexpr uint32_t kJoins = 0x005E90;
// 0044AE: the camera goes after the players. Its place across (word), as it was in the frame before, and the least and the most it
// goes to; up and down it stays
constexpr uint32_t kCameraFollows = 0x0044AE, kCameraX = At(0x3FAE), kCameraBefore = At(0x3FCA);
// 05921A: each floor's scroll screen: whether it goes round (byte), then after another byte where the camera begins, the most and the least
constexpr uint32_t kFloorScreens = 0x05921A;
// 003ADC: everything is drawn, in the game's order of lists; player 1 with his shield and his sword from 003C88 up to 003C98; one
// thing 003DC8 (A0)
constexpr uint32_t kAllDrawn = 0x003ADC, kHeroDrawn = 0x003C88, kAfterHero = 0x003C98, kThingDrawn = 0x003DC8;
// A thing is drawn at kFloorLine - its y down (0 is under the picture)
constexpr int kFloorLine = 240;

} // namespace cps2recomp::msword
