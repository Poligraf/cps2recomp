// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Mega Man 2: The Power Fighters (megaman2, USA 960708): names for what is known of the game's memory, with how each was
// found (PROGRESS.md has more). The game's base register A5 is FF8000 (set at 00112C). It runs its parts as tasks: 001888
// the show, 001E0A the title with a credit in, 00213A a game, 006084 the players who join.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::megaman2 {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// --- coins and the board's settings ---

// Credits (byte, BCD; dumps after 1 to 4 coins), the first chute's: with the chutes on their own the second's are at +8
constexpr uint32_t kCredits = At(0x68);
// The board's settings, in the variables the test menu edits itself (found by stepping each option of its Configuration
// while tracing them, the names from its pictures):
//   coin mode (0-8: 1 coin 1 to 9 credits, 9-10: 2 to 9 coins 1 credit, 11: 2 to start and 1 to go on, 12: free play; 9)
//   continue (0 off, 1 on; on), demo sound (0 off, 1 on; on)
//   difficulty (0-3: easy, normal, hard, very hard; normal)
//   time (0-3: 99, 89, 69, 59; 89)
constexpr uint32_t kSetCoinMode = At(0x90), kSetContinue = At(0x91), kSetDemoSound = At(0x92), kSetDifficulty = At(0x98),
                   kSetTime = At(0x99);
constexpr uint8_t kCoinModeFreePlay = 0x12, kCoinModeStartTwo = 0x11, kCoinModeNew = 9;
// 00842E copies them from the settings memory's record as the board starts; 00853A is its rts
constexpr uint32_t kSettingsRead = 0x00853A;
// What it works out from the coin mode: the free play flag, the flag of "2 to start, 1 to go on", and for each chute the
// coins a credit takes and the credits they give (a byte each; 0101 with either flag, else from the table at 008D90)
constexpr uint32_t kFreePlay = At(0x9A), kStartTwo = At(0x9B), kCoins1 = At(0x64), kCoins2 = At(0x6C), kCoinTable = 0x008D90;

// --- what the game is doing ---

// 1 from the show's start (001888) to a game's (001F9C clears it)
constexpr uint32_t kShow = At(0x81);
constexpr uint32_t kBootFrames = 520; // the board's start is over by then (the show begins at frame 492)
// The step (word), its own step (word) and that one's (words). In the show (001918's table): 0 and 2 the start, 4 QSound's
// notice, 8 the advisory, C the logo, 10 and 20 the story with the title at its end, 14 and 24 a demonstration, 18 and 28
// the high scores; the odd ones between are the fades, and 2C begins again. In a game the step is 2 and kPart says where.
constexpr uint32_t kStep = At(0x0), kPart = At(0x4), kRound = At(0x8), kFight = At(0xC);
enum : uint16_t {
    kShowQSound = 0x04,
    kShowStory = 0x10,
    kShowDemo = 0x14,
    kShowScores = 0x18,
    kShowSecond = 0x10, // (from a part to the same one, later in the loop)
    kShowEnd = 0x2C,
};
constexpr uint16_t kStoryTitle = 6; // kFight in the story, as the title is shown (frames 4,186 to 4,455 of a board's start)
// kPart in a game (0022D6's table): 0 the characters, 2 the story, 4 the rounds, 6 and 8 the continue and the game over, A
// the ending, C back to the show, E the high scores
enum : uint16_t { kPartCharacters = 0, kPartStory = 2, kPartRounds = 4 };
// kRound in the rounds (0022FE's table): 0 begins, 2 the boss chosen, 4 the versus picture, 6 the round, 8 after it. In the
// round kFight (002426's): 0 the entrance, 2 the fight, 4 its end, 6 the tally
enum : uint16_t { kRoundBegins = 0, kRoundBoss = 2, kRoundVersus = 4, kRoundPlay = 6 };
enum : uint16_t { kFightEntrance = 0, kFightOn = 2 };

// The story (word: 0, 2, 4), the boss in it (word: 0 to A the six robots, C the seventh, E the last), the bosses beaten (a
// bit each) and how many
constexpr uint32_t kStory = At(0x100), kBoss = At(0x102), kBeaten = At(0x125), kBeatenCount = At(0x126);
constexpr int kStories = 3, kBosses = 8, kRobots = 6;
// The routines the start at a boss goes through: 014EE8 the story's choice begins, 015016 it ends (and the rounds begin),
// 002362 a round turns to the choice of its boss, 015366 that choice ends
constexpr uint32_t kStoryChoice = 0x014EE8, kStoryChosen = 0x015016, kBossChoice = 0x002362, kBossChosen = 0x015366;

// 002620: the fight's clock takes a tick; 002650 goes on past it
constexpr uint32_t kClockTicks = 0x002620, kClockOver = 0x002650;

// --- the players, the bosses and everything else: objects of one shape ---

constexpr int kPlayers = 2;
constexpr uint32_t Player(int n) {
    return At(0x300 + 0x400 * n);
}
constexpr uint32_t kState = 0x00;      // byte: 0 not there, 1 there, 2 and 3 being hit
constexpr uint32_t kCharacter = 0x03;  // byte: a player's (0 Mega Man, 1 Proto Man, 2 Bass, 3 Duo), a boss's (0 to 15)
constexpr uint32_t kFlipped = 0x0A;    // byte: facing the other way
constexpr uint32_t kX = 0x10, kY = 0x14; // words, up is more
constexpr uint32_t kAttack = 0x22, kHurt = 0x24; // words: its attack's box and its body's, from kBoxes (0: none)
constexpr uint32_t kBoxes = 0x28;      // long: its boxes, each a place from its own (x, y) and half its width and height
constexpr uint32_t kEnergy = 0x50;     // word: a player's 32 at the most (020AE6), a boss's 64 to 128 (03B1BA)
constexpr uint32_t kScore = 0x90;      // long, BCD
constexpr uint32_t kIn = 0xA8;         // byte: a player in the fight
constexpr int kEnergyMost = 0x20;
// A player's special weapons (01FCCC): how many, the one in hand (+147), whether each of the six is had (bytes), and
// their energy (words, 16 at the most: kWeaponMost)
constexpr uint32_t kWeapons = 0x146, kWeaponHad = 0x149, kWeaponEnergy = 0x152;
constexpr int kWeaponCount = 6;
constexpr uint32_t kWeaponMost = At(0x106);
// Whether a player is in the game (byte, for player 1 at FF8380)
constexpr uint32_t kPlaying = 0x80;

// 01FE1C: a player is hit: D0, the strength of it, comes off his energy. 01FE8C: the same for a boss, or what he threw
// (A0), whatever hit it
constexpr uint32_t kPlayerHurt = 0x01FE1C, kEnemyHurt = 0x01FE8C;

// The hit test, in every frame of a fight, and the lists it goes through, which 010080 to 0100BC make as the objects run:
// of words, down from an end, and how many: the players' shots, the enemies, the enemies' shots
constexpr uint32_t kHitTest = 0x01F5E2, kHitTestOver = 0x01F87E;
constexpr uint32_t kShotsEnd = At(0x7370), kEnemiesEnd = At(0x73F0), kEnemyShotsEnd = At(0x7430);
constexpr uint32_t kShots = At(0x718D), kEnemies = At(0x718F), kEnemyShots = At(0x7190);

// The camera: 014494 draws an object at x - kCameraX across and 240 - (y - kCameraY) down
constexpr uint32_t kCameraX = At(0x210), kCameraY = At(0x214);
constexpr int kFloorLine = 240;

// The enemies' objects (the boss, and what some bring with them), and the routine that runs them all in a frame
constexpr uint32_t kEnemyPool = At(0x4D00), kEnemySize = 0x100, kEnemyCount = 0x10;
constexpr uint32_t kEnemiesRun = 0x03AFB6;
// 0C9758: a stage's enemy comes in: its object (A0) is about to be filled in from an entry (A1) of the stage's list, of 16
// bytes: when, its character, what kind of it, its place. The lists are at the words of 0C97AC (from there), three stories for
// each boss of theirs, and begin with the boss. The bosses' characters are 0 to 15 (hex), in the order of the names at 014061
constexpr uint32_t kEnemyComes = 0x0C9758, kEnemyLists = 0x0C97AC, kEntryCharacter = 2;
constexpr uint8_t kLastBoss = 0x15;
// 0094FC: the eight colour sets of the enemies (16 to 23) are about to be loaded, from a list of eight words (A2) in the table
// at 100000, by story and boss
constexpr uint32_t kEnemyColours = 0x0094FC, kColourLists = 0x100000;

// --- a player's frames ---

// 020BBC: the frame of a player's animation (A6) steps; 020C10 puts one (A0) in his record. A frame is 16 bytes: its picture
// (long), its boxes (4 bytes), a word, a long, and at +E a byte of what comes after (0 and FD the next one, FE nothing, else
// a long to go on at) and its time. Each character has two tables of animations (longs): 020C96 the plain ones, 020CA6 the
// same with an arm that shoots.
constexpr uint32_t kFrameSteps = 0x020BBC, kFramePut = 0x020C10;
constexpr uint32_t kAnimations = 0x020C96, kAnimationsShooting = 0x020CA6;
// An enemy's animation (A6): 0100E2 steps it, 010106 puts a frame (A0) in its record, 03C71C begins its animation D0, from the
// boss's table (longs) that 03C74C gives by character. The frames are as the players'. 00FE32 puts it in the lists of what is
// drawn.
constexpr uint32_t kEnemyFrameSteps = 0x0100E2, kEnemyFramePut = 0x010106, kEnemyAnimation = 0x03C71C, kEnemyShown = 0x00FE32;
constexpr uint32_t kBossAnimations = 0x03C74C;
constexpr uint32_t kStanding = 0x91; // byte: animation 0 is on already (it goes on, and is not begun again)
constexpr uint32_t kFrameThen = 0x0E, kFrameTime = 0x0F, kFrameSize = 0x10;

inline uint32_t FromBcd(uint32_t bcd) {
    uint32_t value = 0;
    for (int shift = 28; shift >= 0; shift -= 4) {
        value = value * 10 + ((bcd >> shift) & 0xF);
    }
    return value;
}

} // namespace cps2recomp::megaman2
