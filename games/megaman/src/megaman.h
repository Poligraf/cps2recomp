// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Man: The Power Battle (megaman, CPS-1, USA 951006): names for what is known of the game's memory, with how each was
// found (PROGRESS.md has more). Most were placed from Mega Man 2: The Power Fighters', made from this program
// (tools/portmap.py), and looked at here. The game's base register A5 is FF8000. It runs its parts as tasks: 001808 the show,
// 001DD2 the title with a credit in, 00217C a game.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"
#include "places.h"

namespace cps2recomp::megaman {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t Var(int32_t offset) { // (a variable, by its distance from A5)
    return kVars + static_cast<uint32_t>(offset);
}

// --- coins and the DIP switches ---

// Credits (byte, BCD), the first chute's: with the chutes on their own the second's are at +8
constexpr uint32_t kCredits = Var(0x68);
// 001344 reads the switches into variables as the board starts: the coin mode (0 to 12: 12 free play), the flags of free play
// and of "2 to start, 1 to go on", and for each chute the coins a credit takes and the credits they give (a byte each, from
// the table at 0013A6); continue; demo sound; the difficulty (0 easy to 3 hardest); the time (0
// the longest to 3)
constexpr uint32_t kCoinMode = Var(0x90), kFreePlay = Var(0x98), kStartTwo = Var(0x99), kCoins1 = Var(0x64), kCoins2 = Var(0x6C),
                   kCoinTable = At(0x0013A6);
constexpr uint32_t kSetContinue = Var(0x91), kSetDemoSound = Var(0x92);
constexpr uint8_t kCoinModeFreePlay = 0x12;

// --- what the game is doing ---

// 1 from the show's start (001814) to a game's (001FB4 clears it)
constexpr uint32_t kShow = Var(0x81);
// The board's start takes 474 frames (it uses the show's step for steps of its own); the show has begun after this one
constexpr uint32_t kBootFrames = family::kBootFrames;
// The step (word), its own step (word) and that one's (words). In the show (00189E's table): 0 and 18 a start, 4 the first notice,
// 8 the maker's name, C and 20 the story with the title at its end, 10 and 24 a demonstration, 14 the high scores, 1C another
// notice, 28 the best times; the ones between (with bit 1) are the fades, and 2C begins again
constexpr uint32_t kStep = Var(0x0), kPart = Var(0x4), kRound = Var(0x8), kFight = Var(0xC), kSub = Var(0x10);
// kPart in a game (0022E2's table): 0 it begins, 2 the characters and the course, 4 the rounds, 6 and 8 the continue and the
// game over, A the ending, C back to the show, E the high scores
enum : uint16_t { kPartCharacters = 2, kPartRounds = 4 };
// kRound in the rounds (002626's table): 0 begins, 2 the choice of the boss, 4 the versus picture, 6 the round, 8 after it. In
// the round kFight (0026FC's): 0 the entrance, 2 the fight, 4 its end, 6 the tally
enum : uint16_t { kRoundBegins = 0, kRoundBoss = 2, kRoundVersus = 4, kRoundPlay = 6 };
enum : uint16_t { kFightEntrance = 0, kFightOn = 2 };

// The course (word: 0, 2, 4), the boss in it (word: 0 to A the six robots, C the seventh, E the last), the bosses beaten (a
// bit each) and how many; whether the six are (byte: then the castle comes in place of the choice)
constexpr uint32_t kCourse = Var(0x100), kBoss = Var(0x102), kBeaten = Var(0x125), kBeatenCount = Var(0x126), kSixBeaten = Var(0x11F);
constexpr int kCourses = 3, kBosses = 8, kRobots = 6;
constexpr uint32_t kObjectsOff = Var(0x8B); // byte: no object is shown
// The routines the start at a boss goes through: 0023C2 the characters are chosen and the rounds are to begin (the course is
// read there), 011434 the choice of a boss, 011596 it ends
constexpr uint32_t kRoundsBegin = At(0x0023C2), kBossChoice = At(0x011434), kBossChosen = At(0x011596);

// 00287E: the fight's clock takes a tick; 0028CE goes on past it
constexpr uint32_t kClockTicks = At(0x00287E), kClockOver = At(0x0028CE);

// --- the players, the bosses and everything else: objects of one shape ---

constexpr int kPlayers = 2;
constexpr uint32_t Player(int n) {
    return Var(0x300 + 0x400 * n);
}
constexpr uint32_t kState = 0x00;      // byte: 0 not there, 1 there, 2 and 3 being hit
constexpr uint32_t kCharacter = 0x03;  // byte: a player's (0 Mega Man, 1 Proto Man, 2 Bass), a boss's kind
constexpr uint32_t kStepOf = 0x04;     // byte: 2 playing, 4 beaten
constexpr uint32_t kFlipped = 0x0A;    // byte: facing the other way
constexpr uint32_t kX = 0x10, kY = 0x14; // words, up is more
constexpr uint32_t kFrameNext = 0x18;  // long: the frame after the one shown
constexpr uint32_t kAttack = 0x22, kHurt = 0x24; // words: its attack's box and its body's, from kBoxes (0: none)
constexpr uint32_t kBoxes = 0x28;      // long: its boxes, each a place from its own (x, y) and half its width and height
constexpr uint32_t kEnergy = 0x50;     // word: a player's 16 at the most (01E6AA)
constexpr uint32_t kPlaying = 0x80;    // byte: a player in the game
constexpr uint32_t kScore = 0x90;      // long, BCD
constexpr int kEnergyMost = 0x10;
// A player's special weapons (01E5F0): how many, the one in hand, whether each of the six is had (bytes), and their energy
// (words, kWeaponMost each as a round begins: 01F486)
constexpr uint32_t kWeapons = 0x146, kWeaponHeld = 0x147, kWeaponHad = 0x149, kWeaponEnergy = 0x152;
constexpr int kWeaponCount = 6;
constexpr uint16_t kWeaponMost = 0x1C;

// 01DB10: a player is hit: D0, the strength of it, comes off his energy. 01DB60: the same for something of the enemy's (A0)
constexpr uint32_t kPlayerHurt = At(0x01DB10), kEnemyHurt = At(0x01DB60);

// The hit test, in every frame of a fight, and the lists it goes through, which 00D7CC to 00D80A make as the objects run: of
// words, down from an end, and how many: the players' shots, the enemies, the enemies' shots
constexpr uint32_t kHitTest = At(0x01D608), kHitTestOver = At(0x01D846);
constexpr uint32_t kShotsEnd = Var(0x71E2), kEnemiesEnd = Var(0x7282), kEnemyShotsEnd = Var(0x72C2);
constexpr uint32_t kShots = Var(0x6FF4), kEnemies = Var(0x6FF6), kEnemyShots = Var(0x6FF7);

// The camera: an object is drawn at x - kCameraX across and 240 - (y - kCameraY) down
constexpr uint32_t kCameraX = Var(0x210), kCameraY = Var(0x214);
constexpr int kFloorLine = 240;

// The enemies' objects (the boss, and what some bring with them), and the routine that runs them all in a frame
constexpr uint32_t kEnemyPool = Var(0x4B00), kEnemySize = 0x100, kEnemyCount = 0x10;
constexpr uint32_t kEnemiesRun = At(0x03449A);
// 0F91E6: the list of a stage's enemies is taken from the table at 0F9290 (longs by boss, then by the stage's course, kStageOf),
// 34 bytes an entry: when, its kind (byte 3), which of it (byte 5), its place (words at A and C)
constexpr uint32_t kEnemyList = At(0x0F91E6), kEnemyListHere = Var(0xBE), kEnemyLists = At(0x0F9290);
// Each robot's stage has three versions, a course each, and the courses share them out: which one a boss has (word: 0, 2, 4), and
// the table it is taken from (0115B8: a word a course, how far on its bosses' words are)
constexpr uint32_t kStageOf = Var(0x104), kStagesOf = At(0x011A62);
// The table of the enemies' routines (longs, by kind)
constexpr uint32_t kEnemyKinds = At(0x0344F4), kEnemyKindCount = 0x2C;
// 004E06: a round's colours are loaded: the objects' page of 32 sets first (004E52), from the table at 004EB8 (longs by boss,
// then a page a stage, kStageOf), then the others' (004EFE next). In it 0, 2 and 4 are the characters' and 16 to 23 the boss's
constexpr uint32_t kColoursNext = At(0x004EFE), kColourPages = At(0x004EB8), kColourPage = 0x400, kColourSet = 0x20, kObjectColours = 0x914000;
constexpr uint32_t kBossSet = 16, kBossSets = 8;

// --- a player's frames ---

// 01E75E: the frame of a player's animation (A6) steps; 01E7A6 puts one (A0) in his record. A frame is 16 bytes: its picture
// (long), its boxes (4 bytes), a word, a long, and at +E a byte of what comes after (0 and FD the next one, FE nothing, else
// a long to go on at) and its time. Each character has two tables of animations (longs): 01E830 the plain ones, 01E83C the
// same with an arm that shoots.
constexpr uint32_t kFrameSteps = At(0x01E75E), kFramePut = At(0x01E7A6);
constexpr uint32_t kAnimations = At(0x01E830), kAnimationsShooting = At(0x01E83C);
// An enemy's animation (A6): 00D80C steps it, 00D824 puts a frame (A0) in its record. 00D58A puts it in the lists of what is
// drawn.
constexpr uint32_t kEnemyFrameSteps = At(0x00D80C), kEnemyFramePut = At(0x00D824), kEnemyShown = At(0x00D58A);
constexpr uint32_t kFrameThen = 0x0E, kFrameTime = 0x0F, kFrameSize = 0x10;

// A game is in its fight, between the entrance and the end of it
inline bool FightOn() {
    return !Ram8(kShow) && Ram16(kStep) == 2 && Ram16(kPart) == kPartRounds && Ram16(kRound) == kRoundPlay && Ram16(kFight) == kFightOn;
}

inline uint32_t FromBcd(uint32_t bcd) {
    uint32_t value = 0;
    for (int shift = 28; shift >= 0; shift -= 4) {
        value = value * 10 + ((bcd >> shift) & 0xF);
    }
    return value;
}

} // namespace cps2recomp::megaman
