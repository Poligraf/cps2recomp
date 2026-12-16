// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Captain Commando: the game's addresses in 68000 RAM and ROM, as the translator's listing (work/captcomm/program.lst)
// and memory watches found them. A5 is FF8000. The program is a set of tasks, each waiting for its frames (000DD2).
#pragma once

#include <cstdint>

namespace cps2recomp::captcomm {

// The game's flow
constexpr uint32_t kGameTask = 0xFF806C;    // byte: not 0 while the game's task runs (the scheduler's slot 20: 000D94, 000DC6)
constexpr uint32_t kStep = 0xFFA800;       // word: the game task's step (002DC0: 2 a new game is set up, A play)
constexpr uint16_t kStepPlay = 0xA;         // (002EA0)
constexpr uint32_t kShow = 0xFFA806;       // word: the attract show's part (002D06), below
constexpr uint32_t kShowStep = 0xFFA808;   // word: the part's own step
constexpr uint32_t kRealGame = 0xFFA8BA;   // byte: 1 in a game (001CF0 to 00E6E0); also in the show's story and title
constexpr uint32_t kStage = 0xFFA8CE;      // byte: 0-8
constexpr uint32_t kArea = 0xFFA8D0;       // byte: the part of the stage
constexpr uint32_t kDemo = 0xFF9659;       // byte: the show is playing a demonstration (cleared as a game begins, 00520E)

// The board's settings, worked out from the switches as it starts (000FE4)
constexpr uint32_t kCredits = 0xFFA850;    // four bytes: the coin slots' credits (a four-player cabinet: one each)
constexpr uint32_t kFreePlay = 0xFFA8B6;   // byte: 1 = free play (bank C, bit 2)
constexpr uint32_t kFirstLives = 0xFFA8BD; // byte: the lives a credit gives (bank C, bits 0-1, through 0010B6)

// The stage's clock (004514): minutes and seconds in BCD, and the frames left of this second
constexpr uint32_t kClock = 0xFFF878;
constexpr uint32_t kClockFrames = 0xFFF876;

// The four players' records (cleared and filled in at 0052BC)
constexpr int kPlayers = 4;
constexpr uint32_t kPlayerSize = 0x100;
constexpr uint32_t Player(int n) { return 0xFFA994 + static_cast<uint32_t>(n) * kPlayerSize; }
constexpr uint32_t kInPlay = 0x00;         // byte: 1 = in the game
constexpr uint32_t kState = 0x02;          // word: 2 = played (0 coming in, 4 and 6 down and out)
constexpr uint32_t kHealth = 0x3C;         // word: full is 48
constexpr uint32_t kCharacter = 0xA0;      // byte: 0 Mack, 1 Captain, 2 Ginzu, 3 Baby
constexpr uint32_t kScore = 0xE0;          // long: BCD
constexpr uint32_t kLives = 0xE8;          // byte (0170DA takes one)
constexpr uint16_t kFullHealth = 0x48;

// The camera's record (01BD16): its places (longs, the word first)
constexpr uint32_t kCameraX = 0xFFE99E;    // the picture's left edge is 40 on from it
constexpr uint32_t kCameraY = 0xFFE9A2;
constexpr uint32_t kCameraMove = 0xFFE9B0; // long: this frame's move across, which the players are carried by
constexpr uint32_t kCameraRise = 0xFFE9B4; // long: its move up and down
constexpr uint32_t kCameraMode = 0xFFE994; // byte: 2 = it follows the players (C: held)
constexpr uint32_t kCameraScript = 0xFFE9F0; // word: the part's script's step (01BFE0): 2 to a column, 4 down a slope, 6 to the end
constexpr uint32_t kWaveBeaten = 0xFFF833; // byte: not 0 lets the camera go on from where it waits for a wave (01D45A, 01D486)

// Hooks
constexpr uint32_t kCameraFollows = 0x01CC7A; // the camera's move across, after the players
constexpr uint32_t kShowRuns = 0x002D06;   // the attract show runs its part, every frame
constexpr uint32_t kGameBegins = 0x005216; // a game (or a demonstration) is set up: D0 is its stage, kStage and kArea are set

// The attract show's parts (the table at 002D12)
enum Show : uint16_t {
    kShowBegins = 0x0,
    kShowNotice = 0x2, // (the Japanese board's)
    kShowTitle = 0x4,  // the story, then (its step A) the title
    kShowDemos = 0x6,  // each character's fight and facts
    kShowFour = 0x8,   // four players' fight
    kShowRanking = 0xA,
    kShowEnds = 0xC,
};
constexpr uint16_t kTitleStep = 0xA;

} // namespace cps2recomp::captcomm
