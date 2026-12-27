// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Final Fight: the game's addresses in 68000 RAM and ROM, as the translator's listing (work/ffight/program.lst) and
// memory watches found them. Names and meanings agree with cerroverb's byte-identical disassembly
// (github.com/cerroverb/ffight-disasm, GPLv3: tools/ram.txt, tools/object_fields.txt, tools/names.txt), which shows
// each one from every instruction that reads or writes it; its names are given in brackets where they differ.
#pragma once

#include <cstdint>

namespace cps2recomp::ffight {

// Game state (A5 = 0xFF8000)
constexpr uint32_t kStep = 0xFF8000;            // word: 0 title/attract, 2 char select, 4 stage setup, 6 play, 8 area clear, A stage clear, C ending, E bonus
constexpr uint32_t kCredits = 0xFF804D;         // byte: low byte of 0x4C(a5) word, 0..9
constexpr uint32_t kFreePlay = 0xFF807E;        // byte: 1 = free play (from DIP C bit 2)
constexpr uint32_t kInitialLives = 0xFF8085;    // byte: starting lives from DIP C bits 0-1
constexpr uint32_t kDemoSoundOff = 0xFF8088;    // byte: 1 = demo sound off (from DIP C bit 5)
constexpr uint32_t kClock = 0xFF80AF;           // byte: stage timer (BCD)
constexpr uint32_t kClockTicks = 0xFF80B0;      // word: frames since last clock tick
constexpr uint32_t kStage = 0xFF80BE;           // byte: 0..5 main stages, 6..7 bonus stages
constexpr uint32_t kArea = 0xFF80BF;            // byte: area within stage
constexpr uint32_t kProgression = 0xFF80C1;     // byte: index into 0054FC progression table
constexpr uint32_t kBonusFlag = 0xFF8122;       // byte: 1 on bonus stages

// Scroll & camera
constexpr uint32_t kScroll1X = 0xFF8022;
constexpr uint32_t kScroll1Y = 0xFF8024;
constexpr uint32_t kScroll2X = 0xFF802A;
constexpr uint32_t kScroll2Y = 0xFF802C;
constexpr uint32_t kScroll3X = 0xFF8032;
constexpr uint32_t kScroll3Y = 0xFF8034;
constexpr uint32_t kCameraX = 0xFF8412;         // word: stage camera X
constexpr uint32_t kCameraY = 0xFF8416;         // word: stage camera Y

// Attract mode & screens
constexpr uint32_t kShow = 0xFF1288;            // word (-0x6D78(a5)): attract loop step 0x00..0x14 (the task 0 mode's state, also the ending's) [ram_mode_state]
constexpr uint32_t kShowSub = 0xFF128A;         // word (-0x6D76(a5)): sub-step within show
constexpr uint32_t kContinueScreen = 0xFFD3A8;  // byte (0x53A8(a5)): 1 while neither player's object is in use: continue / game over [ram_no_players]
constexpr uint32_t kDemo = 0xFFD6AC;            // byte (0x56AC(a5)): 1 during attract demo

// Players (2 slots, 0xC0 bytes each)
constexpr uint32_t kPlayer = 0xFF8568;
constexpr uint32_t kPlayerSize = 0xC0;
constexpr uint32_t kInPlay = 0x00;              // byte: 1 when active
constexpr uint32_t kObjState = 0x02;            // 4 bytes: state, sub-state and two steps below it (players: 0 init, 2 play, 4 dead, 6 off, 8 intro, A outro, C held)
constexpr uint32_t kX = 0x06;                   // word
constexpr uint32_t kY = 0x0A;                   // word: height on screen (16.16, the word is the pixel)
constexpr uint32_t kZ = 0x0E;                   // word: floor position, where its shadow is (y on the ground) [obj_depth]
constexpr uint32_t kCharacter = 0x14;           // byte: 0..2
constexpr uint32_t kHealth = 0x18;              // word: current health
constexpr uint32_t kRedHealth = 0x1A;           // word: trailing red bar health
constexpr uint32_t kMaxHealth = 0x1C;           // word: max health (0x0090)
constexpr uint32_t kAnimScript = 0x20;          // long: animation script (obj_anim_start)
constexpr uint32_t kAnimFrame = 0x24;           // long: the frame shown; its bytes +4 and +5 are the body and attack box ids
constexpr uint32_t kFrameTime = 0x28;           // byte: game frames left of that frame
constexpr uint32_t kLives = 0x80;               // byte: remaining lives
constexpr uint32_t kSavedChar = 0x81;           // byte: character chosen at select (player_char_set copies it to +0x14) [plr_char_pick]
constexpr uint32_t kScore = 0x84;               // long: BCD score

constexpr uint32_t Player(int n) { return kPlayer + static_cast<uint32_t>(n) * kPlayerSize; }

// Every 0xC0-byte object (players, enemies, bosses, weapons, containers, items, the stage's own handler objects)
constexpr uint32_t kActive = 0x00;              // byte: slot in use
constexpr uint32_t kOnScreen = 0x01;            // byte
constexpr uint32_t kClass = 0x12;               // byte: 0 player, 2 enemy, 4 boss, 6 weapon, 8 handler, A container, C unique
constexpr uint32_t kType = 0x13;                // byte: type within the class (the run loops dispatch on it); players: 0, 1
constexpr uint32_t kVariant = 0x14;             // byte: players: the character (kCharacter); others: sub-type or palette
constexpr uint32_t kHitPause = 0x17;            // byte: hit stop (6 on both objects of a hit)
constexpr uint32_t kBodyBox = 0x2C;             // byte: vulnerability box id, an 8-byte entry of kBoxTable's body boxes (0: none)
constexpr uint32_t kAttackBox = 0x2D;           // byte: attack box id, a 0x10-byte entry of its attack boxes (0: none)
constexpr uint32_t kFacing = 0x2E;              // byte: 0 right, 1 left (boxes and x offsets mirror with it)
constexpr uint32_t kBoxTable = 0x38;            // long: the object's box table (player_tables_set and the types' own)
constexpr uint32_t kAttacker = 0x3C;            // word: low word of the address of its last attacker
constexpr uint32_t kXSpeed = 0x50;              // word: 8.8, added to x
constexpr uint32_t kYSpeed = 0x54;              // word
constexpr uint32_t kDifficulty = 0x60;          // byte: the object's row of the difficulty tables
constexpr uint32_t kInvulnerable = 0x61;        // byte: nonzero: no vulnerability box (drop-in, dead)
constexpr uint32_t kAttackRect = 0x70;          // long: attack box entry obj_boxes_update chose this frame (0: none)
constexpr uint32_t kAttackX = 0x74;             // word: its centre
constexpr uint32_t kAttackY = 0x76;             // word
constexpr uint32_t kBodyRect = 0x78;            // long: vulnerability box entry chosen this frame (0: none)
constexpr uint32_t kBodyX = 0x7C;               // word: its centre (x + entry word 0, mirrored by kFacing)
constexpr uint32_t kBodyY = 0x7E;               // word: y + entry word 1
constexpr uint32_t kNextLife = 0x92;            // word (players): score of the next bonus life
// A box entry (body: 8 bytes; attack: 0x10): words x and y offsets, half width, half height; attack boxes then
// +8 damage, +0xB hit type, +0xC sound
constexpr uint32_t kBoxHalfWidth = 0x04;
constexpr uint32_t kBoxHalfHeight = 0x06;
constexpr uint32_t kBoxDamage = 0x08;

// The object pools: first slot and slots (each 0xC0 bytes), and the loop that runs them each frame in game
constexpr uint32_t kEnemies = 0xFF86E8;         // 13 slots, run by kEnemiesRun
constexpr uint32_t kEnemySlots = 13;
constexpr uint32_t kWeapons = 0xFF90A8;         // 6 slots
constexpr uint32_t kWeaponSlots = 6;
constexpr uint32_t kBosses = 0xFF9528;          // 8 slots, run by kBossesRun
constexpr uint32_t kBossSlots = 8;
constexpr uint32_t kHandlers = 0xFF9B28;        // 30 slots: the stage's own objects (a screen shake, a sign shown when the screen has not scrolled for a while...)
constexpr uint32_t kHandlerSlots = 30;
constexpr uint32_t kContainers = 0xFFB2E8;      // 16 slots
constexpr uint32_t kContainerSlots = 16;
constexpr uint32_t kItems = 0xFFBEE8;           // 10 slots
constexpr uint32_t kItemSlots = 10;
constexpr uint32_t kBossCurrent = 0xFF812E;     // word: low address of the boss object in play

// The camera, the spawners and the round
constexpr uint32_t kCameraHold = 0xFF8116;      // byte: while set the camera does not follow the players
constexpr uint32_t kAreaSpawner = 0xFFB1A8;     // 0x40 bytes: places the area's list of objects at its start
constexpr uint32_t kScrollSpawner = 0xFFB1E8;   // 0x40 bytes: places each entry of its list (+6) as the camera's left edge or y passes the entry's
constexpr uint32_t kWaveCount = 0xFF11A8;       // word: objects the wave in progress placed (up to 10)
constexpr uint32_t kEnemyCounts = 0xFF1154;     // 5 bytes: enemies alive by spawn group, capped by difficulty
constexpr uint32_t kAreaClear = 0xFF8129;       // byte: 1 once the area's end is reached
constexpr uint32_t kRoundIntro = 0xFF812A;      // byte: set from a round's start until its READY and START messages end; stops the time
constexpr uint32_t kEnemiesDie = 0xFF812B;      // byte: set by a boss's death: the enemies' HP goes to 0xFFFF and the spawners stop
constexpr uint32_t kTimeStart = 0xFF80BA;       // word: the round's time (BCD) as it began

// The game and its difficulty
constexpr uint32_t kInGame = 0xFF8082;          // byte: 1 from the credit taken to game over, 0 in attract mode
constexpr uint32_t kFrameCount = 0xFF80A6;      // word: frames of the running mode
constexpr uint32_t kDifficultyLevel = 0xFF80A8; // word: climbs as play goes on (difficulty_tick), from the DIP's start
constexpr uint32_t kDifficultyRate = 0xFF80AC;  // word: the DIP's rate of that climb
constexpr uint32_t kDifficultyMin = 0xFF80BC;   // word
constexpr uint32_t kPlayersJoined = 0xFF807F;   // byte: bit 0 player 1, bit 1 player 2
constexpr uint32_t kRng = 0xFF1150;             // word: rng_next's state (0: seeded 0x2472)
constexpr uint32_t kTopScore = 0xFF80A0;        // long, BCD
constexpr uint32_t kHiscores = 0xFF8520;        // 5 entries of 8 bytes: BCD score, then initials

// 68000 code
constexpr uint32_t kGameBegins = 0x004C54;      // right after kStage/kArea/kProgression are cleared
constexpr uint32_t kEnemiesRun = 0x0057B4;      // runs every enemy (kEnemies) [enemies_run]
constexpr uint32_t kBossesRun = 0x0059DC;       // runs every boss (kBosses) [bosses_run]
constexpr uint32_t kWeaponsRun = 0x005924;
constexpr uint32_t kContainersRun = 0x005966;
constexpr uint32_t kItemsRun = 0x005F88;
constexpr uint32_t kObjGroupsRun = 0x00562A;    // every group above once a frame in game
constexpr uint32_t kBoxesUpdate = 0x00328A;     // a6 = object: kAttackRect and kBodyRect from its box ids [obj_boxes_update]
constexpr uint32_t kAnimStart = 0x003AE2;       // a6 = object, a1 = script [obj_anim_start]
constexpr uint32_t kSpawnEntry = 0x00616A;      // a3 = spawn entry: places one object
constexpr uint32_t kNextArea = 0x004E70;        // area + 1, or the stage's end [game_state_8_next_area]

// Attract show indices (0x170CC jump table, steps of 2)
enum Show : uint16_t {
    kShowBoot = 0x00,
    kShowStory1 = 0x02,
    kShowStory2 = 0x04,
    kShowStory3 = 0x06,
    kShowProfiles = 0x08,
    kShowTitle = 0x0A,
    kShowDemo1 = 0x0C,
    kShowDemo2 = 0x0E,
    kShowDemo3 = 0x10,
    kShowRanking = 0x12,
    kShowEnd = 0x14,
    kShowLoopEnd = 0x16,
};

} // namespace cps2recomp::ffight
