// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons: the game's addresses in 68000 RAM and ROM, as the translator's listing (work/kod/program.lst)
// and memory watches found them. A5 is FF8000. The program is a set of tasks, sixteen records of 10 bytes from FF0000,
// each waiting for its frames.
#pragma once

#include <cstdint>

namespace cps2recomp::kod {

// The game's flow: its task (004340) runs a step from the table at 00435A
constexpr uint32_t kInGame = 0xFF0E46;     // byte: 1 from a game's start to its end (004376, 004548; 002972 clears it)
constexpr uint32_t kPlaying = 0xFF0E47;    // byte: who is playing, a bit each player
constexpr uint32_t kStep = 0xFF0E3E;       // byte: the game task's step, below
enum Step : uint8_t {
    kStepBegins = 0x0,  // a game begins (004376)
    kStepStage = 0x4,   // a stage is set up (0043D4)
    kStepEntrance = 0x8,
    kStepPlay = 0xC,    // the stage is played (00446E)
    kStepCleared = 0x10,
    kStepOver = 0x14,
    kStepEnding = 0x18,
};
constexpr uint32_t kStage = 0xFF0E49;      // byte: 0-15 (cleared with the game task's record at 004542; 0056F8 goes on)
constexpr int kStages = 16;

// The board's settings, worked out from the switches as the show starts (0027A2, 068120): each of the three coin
// slots has a record of 10 bytes
constexpr uint32_t Slot(int n) { return 0xFF1066 + static_cast<uint32_t>(n) * 0x10; }
constexpr uint32_t kCredits = 0x02;        // byte: the slot's credits
constexpr uint32_t kFreePlay = 0x08;       // byte: 4 = free play (bank C, bit 2)
constexpr uint32_t kExtraLives = 0xFF9DE0; // word: the lives a credit gives, less one (bank B, bits 3-5, through 068200)

// The stage's clock (the record at FFE082, 009C88): seconds, and the frames left of this one (150 each)
constexpr uint32_t kClock = 0xFFE084;
constexpr uint32_t kClockFrames = 0xFFE086;
constexpr uint16_t kClockTick = 0x96;

// The three players' records (002E16)
constexpr int kPlayers = 3;
constexpr uint32_t kPlayerSize = 0x100;
constexpr uint32_t Player(int n) { return 0xFF125A + static_cast<uint32_t>(n) * kPlayerSize; }
constexpr uint32_t kInPlay = 0x00;         // byte: 1 = in the game
constexpr uint32_t kNumber = 0x02;         // byte: the player, from 0
constexpr uint32_t kLives = 0x03;          // byte: lives left after this one
constexpr uint32_t kX = 0x08;              // word: across the stage
constexpr uint32_t kCharacter = 0x36;      // byte (low four bits): 0 Elf, 1 Wizard, 2 Fighter, 3 Cleric, 4 Dwarf
constexpr uint32_t kHealth = 0x40;         // word (006F30 takes from it)
constexpr uint32_t kFullHealth = 0x46;     // word: what health is filled to (0048B6)
constexpr uint32_t kLevel = 0x48;          // byte: from 0 (the panel's "L 1")
constexpr uint32_t kScore = 0x68;          // long: the experience points, BCD (the panel's "EP")

// The stage's camera (scroll 2's record, FF1136): its place across and up, words. 00E5FA and 00E67E move it after the
// players, at most three pixels a frame; the stage's own routine (the table at 00E38A) then keeps it within the
// stage's bounds
constexpr uint32_t kCamera = 0xFF1136;
constexpr uint32_t kCameraX = kCamera + 0x08;
constexpr uint32_t kCameraY = kCamera + 0x0C;
constexpr uint32_t kCameraMode = kCamera + 0x50; // byte: 2 = it follows the players; 1 = held, while a wave of enemies
                                                 // is fought (04BA16 and the like, when the camera reaches them)
constexpr uint8_t kCameraHeld = 1, kCameraFollowing = 2;

// The attract show (002954, from FF9E4C): its step (2 while it runs), its part (the table at 0029C8) and the part's step
constexpr uint32_t kShowStep = 0xFF9E4C;
constexpr uint32_t kShow = 0xFF9E4D;
constexpr uint32_t kShowPartStep = 0xFF9E4E;
enum Show : uint8_t {
    kShowTitle = 0x00,    // the title (also 0A and 16)
    kShowDemo = 0x02,     // a fight on stage 5 (0C: stage 8, 18: stage 11)
    kShowStory = 0x04,    // the story (0E, 1A)
    kShowPeople = 0x06,   // the characters, one by one (10)
    kShowRanking = 0x08,  // (12, 1C)
    kShowNotice = 0x14,   // the Japanese board's notice
    kShowLast = 0x1C,
};
constexpr uint8_t kTitleShown = 0x10; // (the title's step once it is all there)

// Hooks
constexpr uint32_t kGameBegins = 0x004376;    // the game task's step 0: a game begins (the stage is 0)
constexpr uint32_t kShowRuns = 0x0029BA;      // the attract show runs its part, every frame
constexpr uint32_t kCameraFollows = 0x00E5FA; // the camera's move across, after the players
constexpr uint32_t kCameraFollowsBack = 0x00E67E; // ... both ways
constexpr uint32_t kCameraRuns = 0x00DE60;    // the camera does what its mode says, every frame (the table at 00DE2C)

} // namespace cps2recomp::kod
