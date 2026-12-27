// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round: where the game keeps what these sources need. A5 = FF8000. All of it read in the program's
// listing (work/knights/program.lst) and seen in play: traces of the bytes beside pictures of the same frames.
#pragma once

#include <cstdint>

namespace cps2recomp::knights {

// --- the game ---
constexpr uint32_t kMode = 0xFFA4AA;       // byte: below (001CAA, 0020A0, 00A120)
enum Mode : uint8_t {
    kModeShow = 0,   // the attract show
    kModePlay = 1,   // a game, from its first stage to its end
    kModeCredit = 2, // a credit is in: push Start
    kModeSelect = 3, // the knights are chosen (two players on one chute)
};
constexpr uint32_t kStep = 0xFFA400;       // word: the game task's step (the table at 0103AC), below
constexpr uint16_t kStepPlay = 0xC;        // the stage is played (010472)
constexpr uint32_t kStage = 0xFFA4C4;      // byte: 0-6 (0063B0 clears it with the area as a game begins, 00C7E4 goes on)
constexpr uint32_t kArea = 0xFFA4C5;       // byte: the part of the stage (010506)
constexpr int kStages = 7;
constexpr uint32_t kChosen = 0xFF8A50;     // byte: the knight player 1 chose (006860 makes it his +B0)
constexpr int kFloor = 224;                // (the picture's line of depth 0)
constexpr uint32_t kIn = 0xFFA4A5;         // byte: who is in the game, a bit each

// --- coins ---
constexpr uint32_t kCredits = 0xFFA450;    // byte: the first chute's (or the only one's) credits, up to 9; 2 and 3 after it

// --- the clock --- (counted in the vertical blank: 000BAE)
constexpr uint32_t kClock = 0xFFE7D8;       // long: 0, the minutes and the seconds left (BCD), and the byte below; all 0: time over
constexpr uint32_t kClockFrames = 0xFFE7DB; // byte: the frames of a second gone by, up to 3C

// --- the players ---
constexpr int kPlayers = 3;
constexpr uint32_t kPlayerSize = 0x120;
constexpr uint32_t Player(int n) { return 0xFFAB9C + static_cast<uint32_t>(n) * kPlayerSize; }
constexpr uint32_t kInPlay = 0x00;         // byte: not 0 = in the game
constexpr uint32_t kPlace = 0x0F;          // byte: which player, 0-2
constexpr uint32_t kFullHealth = 0x06;     // word: what health is when full (50: 006870, 006F84)
constexpr uint32_t kHealth = 0x08;         // word (and the bar's, which follows it, after it)
constexpr uint32_t kX = 0x10;              // word: across the stage
constexpr uint32_t kAbove = 0x14;          // word: above the ground
constexpr uint32_t kDepth = 0x18;          // word: up the picture from its nearest line
constexpr uint32_t kColours = 0x2C;        // byte: his palette (0072AE)
constexpr uint32_t kFrame = 0x30;          // long: the frame of his action (003924)
constexpr uint32_t kCharacter = 0xB0;      // byte: 0 Lancelot, 1 Arthur, 2 Perceval
constexpr uint32_t kLevel = 0xB2;          // byte: 0-15
constexpr uint32_t kArmour = 0xB3;         // byte: 0-4, by his level (0056FA), whose frames his actions take
constexpr uint32_t kWeaponColours = 0xB5;  // byte: his weapon's palette
constexpr uint32_t kPointsAt = 0xD2;       // word: his list of points to count
constexpr uint32_t kLives = 0xDA;          // byte: lives left after this one, BCD (006954)
constexpr uint32_t kScore = 0xF0;          // long: BCD (00B336)

constexpr uint32_t kPanelAt = 0xFA;        // long: his panel in the text screen (006822)
constexpr uint32_t kJoins = 0xFE;          // word: his panel's step: joining, choosing, continuing (00AD6C)

// --- the enemies ---
constexpr uint32_t kEnemies = 0xFFB37C;    // sixteen records (00F1CA)
constexpr uint32_t kEnemySize = 0xC0;
constexpr int kEnemyCount = 16;            // (+00 in play, +08 health, as a player's)
constexpr uint32_t kTarget = 0xA0;         // word: the player he goes for

// --- the camera --- (scroll 2's record)
constexpr uint32_t kCamera = 0xFFA75C;
constexpr uint32_t kCameraX = kCamera + 0x10;
constexpr uint32_t kCameraY = kCamera + 0x14;
constexpr uint32_t kColumn = 0x24;         // word: the column 01A944 draws
constexpr uint32_t kCameraEnd = 0x26;      // word: the area's right end (its table's first word, 006CA6)

// --- the attract show --- (the task at 00F680)
constexpr uint32_t kShow = 0xFFA406;       // word: its part, below (the table at 00F6C0)
constexpr uint32_t kShowStep = 0xFFA408;   // word: the part's step
constexpr uint32_t kShowRound = 0xFF8AAE;  // byte: 0-2, which knight is shown; the story in place of the sword when 1
enum Show : uint16_t {
    kShowStarts = 0x0,
    kShowSword = 0x2,   // the sword and the gauntlet
    kShowStory = 0x4,   // Arthur draws Excalibur
    kShowTitle = 0x6,
    kShowKnight = 0x8,  // a knight, his picture and powers
    kShowLesson = 0xA,  // how to play
    kShowDemo = 0xC,    // a fight on stage 1, 2 or 3
    kShowRanking = 0xE,
};

// --- places in the program ---
constexpr uint32_t kGameBegins = 0x0063B4;  // a game (or a demonstration) is set up, its stage and area just cleared
constexpr uint32_t kShowRuns = 0x00F6B4;    // the show runs its part, every frame
constexpr uint32_t kNextPart = 0x010506;    // the part is over: on to the next, or the stage's end (asked by the stage's own objects)
constexpr uint32_t kCameraFollows = 0x01A99C; // the camera's move after the players, every frame of play
constexpr uint32_t kCameraFollowed = 0x01AA54; // ... its end for player 1 alone: the player kept in the picture
constexpr uint32_t kActionBegins = 0x003904; // an object's action begins: its table in a4, which of it in d0
constexpr uint32_t kFrameBegins = 0x003910; // ... at the frame in a4
constexpr uint32_t kActionSteps = 0x003918; // ... goes on
constexpr uint32_t kPutFrame = 0x003924;    // the frame in a4 put in the object's record
constexpr uint32_t kDressKnight = 0x0056FA; // a knight's armour, weapon and colours by his level
constexpr uint32_t kEnemiesRunFirst = 0x00F19A; // the enemies' turns, every frame of play: some of them
constexpr uint32_t kEnemiesRun = 0x00F1CA;  // ... and the others
constexpr uint32_t kBlowsRun = 0x00F262;    // ... what they throw's
constexpr uint32_t kThingsRun = 0x00F2E2;   // ... the stage's things' (barrels, food, the boss's scripts)
constexpr uint32_t kDrawColumn = 0x01A944;  // scroll 2's column at kColumn put in video memory

} // namespace cps2recomp::knights
