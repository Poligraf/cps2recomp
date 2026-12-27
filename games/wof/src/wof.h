// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate (wof, World 921031): names for what is known of the game's memory and program, with how each was
// found (PROGRESS.md has more). The game keeps its variables at A5 = FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::wof {

constexpr uint32_t kVars = 0xFF8000; // A5
// An address of the work RAM as the program has it in an address register: from A5 (FFFF8000) or a word, its sign in
// the top byte, which its compares take too (cmpa.w a0,a1: whether a player found is the one looking)
constexpr uint32_t InRegister(uint32_t address) {
    return 0xFF000000u | address;
}

// The board's start (006AA2): the version's screen, then a wait of 0x78 frames (006B78); the warning (006B98), then
// one of 0xB4 (006B9E); then the attract show's task is started (006BC6), whose first part is the title. "Straight to
// the title" runs the start unseen (as the toolkit's online play expects: Port::OnlineSkipIntro) up to 006BC6, and
// leaves the two waits out so that it is short.
constexpr uint32_t kVersionWait = 0x006B78, kVersionWaitOver = 0x006B80;
constexpr uint32_t kWarningWait = 0x006B9E, kWarningWaitOver = 0x006BA6;
constexpr uint32_t kShowStarts = 0x006BC6;

// The attract show's parts (modes.cpp): the story, the title, a demonstration, the score ranking, the character ranking
// and the characters' profiles, each a routine the show's loop (009EC8) calls. A new board's show has begun by frame
// 600 (its start, unseen or not, is over by about 500), when the modes may begin.
constexpr uint32_t kShowStory = 0x00A1AA, kShowTitle = 0x009F1A, kShowDemonstration = 0x00A058, kShowScores = 0x00A13A,
                   kShowCharacterRanking = 0x00A5B4, kShowProfiles = 0x00A60C;
constexpr uint64_t kShowFrames = 600;

// A game paid for is on (byte: 1 from 006ECE, as a credit's game starts the game's task; cleared at its game over,
// 00B9F0; the show's demonstrations run the same task without it)
constexpr uint32_t kGameOn = kVars - 0x1C56;

// The camera (words: across and up and down, in the stage; 00B308 puts both to 0 as a stage's part begins)
constexpr uint32_t kCameraX = kVars - 0x574, kCameraY = kVars - 0x570;
// The camera's frame (viewer.cpp): 0186AC moves it after the players, then the drawing of what it crossed: a column
// moved right, left, a row moved down, up; three pixels a frame at most
constexpr uint32_t kCameraMoves = 0x0186AC;
constexpr uint32_t kDrawRight = 0x01890E, kDrawLeft = 0x018974, kDrawDown = 0x0189D2, kDrawUp = 0x018A30;
constexpr int kMostStep = 3;

// Each of the three coin chutes' records (16 bytes from FF62EE; 006C62 walks them), its credits at +9 (byte; found
// from dumps after a coin)
constexpr uint32_t kChute = kVars - 0x1D12, kChuteSize = 0x10, kChuteCredits = 9;

// The settings memory's record as the game keeps it (A5-7F24, FF00DC: all 0x80 bytes of the settings memory, read a
// byte at a time by 0108E8 as the board starts; its first eight are a signature, 0106E8 checks them against 010B02
// and writes the defaults if they differ). The test menu's Configuration page (05E336) shows, in this order:
//   +08 coin mode (0-9; 9 FREE PLAY, 8 "2 coins start, 1 coin continue")   +09 continue (0 off, 1 on; on)
//   +0B monitor flip (0 off)   +0A demo sound (0 off, 1 on; off)   +0C sound (0 QSound, 1 mono)
//   +0D players (0 three, a chute each; 1 three, one chute; 2 two, one chute)
//   +0E difficulty (0 extra easy ... 3 normal ... 7 hardest; 3)
//   +0F lives on Start and on a continue (0-3: 1/1 ... 4/4; 4-7: 1/2, 2/3, 3/4, 4/5; 1: two and two)
//   +10 extend (0 none, 1 100,000, 2 300,000, 3 100,000, 300,000, 500,000 and 1,000,000; 2)
// (the choices' words from the page's tables of text, 05E72A on; a new board's values from its settings memory)
constexpr uint32_t kSettings = kVars - 0x7F24;
// 01070C copies each into a variable the game plays by (the same order: kSet...). Then the coin set-up (010756, to
// its rts at 0107D8) works out the rest from them: the players and chutes (kThreePlayers, kChuteEach, from 0107EE by
// +0D), coins and credits, the game's own free play (kFreePlay: set, and kChuteEach cleared, by coin mode 9), the
// extend's scores (from 0107F4 by +10) and the lives (from 010804 by +0F).
constexpr uint32_t kSetCoinMode = kVars - 0x1C4F, kSetContinue = kVars - 0x1C4C, kSetDemoSound = kVars - 0x1C4D,
                   kSetPlayers = kVars - 0x1C4E, kSetDifficulty = kVars - 0x1C50, kSetLives = kVars - 0x1C48,
                   kSetExtend = kVars - 0x1C57;
constexpr uint32_t kCoinSetUp = 0x010756;
constexpr uint8_t kCoinModeFreePlay = 9;
// The game's own free play (byte, 0 or FF: Start takes no credit), and its players and chutes (bytes, 0 or FF): three
// players (else two), a chute each (else one for all)
constexpr uint32_t kFreePlay = kVars - 0x1C5A, kThreePlayers = kVars - 0x1C46, kChuteEach = kVars - 0x1C44;

// The game's step (word; the jump table at 00AD8E): 0 a game begins (00ADB6), 4 a stage's start (00AE90), 8 it is
// played (00AEC6), 0C a stage's end, 10 the ending (00B028, past the last stage), 14 a stage's scripted part (set by
// the stage's own objects, 00FA80 on: the round's banner and map over its first frames among them), 1C the clock run
// out (011F12)
constexpr uint32_t kStep = kVars - 0x1CDE;
constexpr uint16_t kStepPlay = 0x08;
// 00ADB6: a game begins (step 0), before it takes its lives and difficulty
constexpr uint32_t kGameStarts = 0x00ADB6;
// 00AE50: a game's start has set its stage (00AE48, from a setting of the board's that is 0) and steps on to its first
constexpr uint32_t kGameBegins = 0x00AE50;

// The stage (byte): the game's fourteen parts, 0-0D (game.cpp's start_stage names them), stepped on at a part's end
// (00B01C); past 0D the ending
constexpr uint32_t kStage = kVars - 0x78;
constexpr int kStages = 14;

// The stage's clock (011EF6, every frame while the step is 8): seconds (byte, binary) with a fraction below them (byte,
// 4 taken from it a frame), and minutes (byte); 0:00 gone, the step is 1C
constexpr uint32_t kClockSeconds = kVars + 0x1B2, kClockFraction = kVars + 0x1B3, kClockMinutes = kVars + 0x1B4;

// The players: three records of 0xE0 bytes from FFBE1C (3E1C(a5), 3EFC(a5), 3FDC(a5): 002112 starts them)
constexpr int kPlayers = 3;
constexpr uint32_t kPlayer = kVars + 0x3E1C, kPlayerSize = 0xE0;
inline uint32_t Player(int n) {
    return kPlayer + kPlayerSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kInPlay = 0x00;    // byte: 1 while the player is in the game (002120)
constexpr uint32_t kCharacter = 0x20; // word: who it is (003080)
constexpr uint32_t kHealth = 0x82;    // word: health (0x68 full: 05ACC4 as a life begins; below 0 when it is lost)
constexpr int16_t kHealthFull = 0x68;
// Lives (a byte each player, from FF7F9B: 003038 shows the number less one by the player's name; 2 as a game begins
// with a new board's settings) and scores (BCD longs from FF7F8C, 002FDA)
constexpr uint32_t kLives = kVars - 0x65, kScores = kVars - 0x74;

} // namespace cps2recomp::wof
