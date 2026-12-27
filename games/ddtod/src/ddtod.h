// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dungeons & Dragons: Tower of Doom (ddtod, Europe 940412): names for what is known of the game's memory, with how
// each was found (PROGRESS.md has more). The game keeps its variables at A5 = FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::ddtod {

constexpr uint32_t kVars = 0xFF8000; // A5

// --- The show (the attract), run by the first task the board starts (02F554, its loop 02F954): a record at A5-707C
// (FF0F84) whose +0 is 2 once the board's start is over, +1 the part of the show (a step of two, the table at 02F9E4)
// and +2 the part's own step (0 while it sets itself up). Each part ends by moving +1 on and clearing +2 (02FA2E), and
// the last (24) begins the loop again. Found with --trace over a whole loop and pictures of each part.
constexpr uint32_t kShow = kVars - 0x707C, kShowPart = kShow + 1, kShowPartStep = kShow + 2;
constexpr uint8_t kShowEnd = 0x24;
enum class ShowPart { Other, Notices, Title, Demonstration, Scores, Story, Characters };
constexpr ShowPart Part(uint8_t part) {
    switch (part) {
    case 0x00: case 0x02: return ShowPart::Notices;     // the warning and QSound's notice; the EPA's
    case 0x04: case 0x0E: case 0x12: case 0x16: case 0x22: return ShowPart::Title;
    case 0x06: case 0x10: case 0x18: case 0x1E: return ShowPart::Demonstration;
    case 0x08: case 0x1A: case 0x20: return ShowPart::Scores; // the ranking
    case 0x0A: case 0x0C: case 0x1C: return ShowPart::Story;  // the map and the story, in three parts
    case 0x14: return ShowPart::Characters;                   // the four characters' files
    default: return ShowPart::Other;
    }
}
constexpr uint8_t kShowTitle = 0x04;

// --- The game: A5+42 is the part a game is in (0 none: the show; 4 the choice of characters, 8 the names and the night
// at the inn, 0C a stage's start, 10 playing it, 14 the shop, 18 the game over), the same for the show's demonstrations.
// A5+4B is 1 from a player's Start to the game over (0 in the demonstrations; A5+5F is 1 while a stage is played, a
// demonstration's too). Traced through a game's start, its game over and the show.
constexpr uint32_t kPhase = kVars + 0x42, kGameOn = kVars + 0x4B;
constexpr uint8_t kPhaseSelect = 0x04, kPhasePlaying = 0x10;
// The stage's clock, which the panel does not show (word, frames: 047030 counts it down while a stage is played, and
// TIME OVER ends the players' game at 0), and what it was set to at the stage's start (from the tables at 038440 and
// 041800 by the stage: 0383DA, 04178A; put back by a continue, 03B74A)
constexpr uint32_t kClock = kVars + 0x68, kClockStart = kVars - 0x6BCE;
// The stage's scene (byte: each of the map's stages and their parts; set by each scene's code as it moves on, 0406B0
// and the like, and read by the scenes' tables, 0044C0)
constexpr uint32_t kScene = kVars + 0x56;

// --- Coins: four chutes, a record of 0x10 bytes each from A5+588 (made at the board's start by 002936 from the
// settings): +2 the credits (byte, at most 9: found from dumps after one, two and three coins; 0022D2 adds them), +4 and
// +5 the coins a credit and the credits they give (from the table at 002A44 by the coin setting), +8 free play (1 when the
// coin setting is 9, which the test menu does not offer: the title then says FREE PLAY and Start needs no credit), +9 4
// for the coin setting 8 (two coins to start, one to continue), +C and +D the start mode's (the table at 002A3A), +F
// continue
constexpr uint32_t kChutes = kVars + 0x588, kChuteSize = 0x10;
constexpr int kChuteCount = 4;
constexpr uint32_t Chute(int n) {
    return kChutes + kChuteSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kChuteCredits = 0x2, kChuteFreePlay = 0x8, kChuteContinue = 0xF;
constexpr uint32_t kCredits = kChutes + kChuteCredits; // (the first chute's: all players' with one chute)

// --- The settings as the game uses them, copied from the settings memory's record (A5-7196, FF0E6A) by 001274 at the
// board's start (001248, called at 000A74) and when the test menu is left (0012BC saves them, then the same copy); its
// rts is 0012B4. 00137C puts a new board's value in for one out of range (the table at 001458: the record of a new
// board). The test menu (System configuration) works on a copy at FF1F2E in the same order and saves it on leaving.
constexpr uint32_t kSetCoin = kVars + 0x3A;       // 0-7 1C1C, 1C2C, 1C3C, 1C4C, 1C6C, 2C1C, 3C1C, 4C1C; 8 two to start, one to continue (0)
constexpr uint32_t kSetContinue = kVars + 0x3B;   // 0 off, 1 on (1)
constexpr uint32_t kSetFreePlay = kVars + 0x3C;   // 1 when the coin setting is 9 (00137C works it out; never, as 9 is put back)
constexpr uint32_t kSetFlip = kVars + 0x3D;       // monitor flip: 0 off, 1 on (000D58 puts it in the video's control word)
constexpr uint32_t kSetDemoSound = kVars + 0x3E;  // 0 off, 1 on (0): with no game on, the sounds asked for are dropped (1235DA)
constexpr uint32_t kSetSound = kVars + 0x3F;      // 0 stereo (QSound), 1 mono (000B66)
constexpr uint32_t kSetStartMode = kVars + 0x40;  // 0 four players, a chute each ("4 shooters"); 1 four, one chute; 2 three, a
                                                  // chute each; 3 three, one chute; 4 two, one chute (0)
constexpr uint32_t kSetDifficulty = kVars + 0x41; // 0-7: the test menu's level 1-8 (3); also put in A5+7732 (word)
constexpr uint32_t kSetLanguage = kVars + 0x7A;   // word: 0404 English, 0505 Spanish, 0606 French, 0707 German, 0808 Italian
constexpr uint32_t kDifficultyCopy = kVars + 0x7732;

// --- The players: four records of 0x100 bytes from A5+6C8 (FF86C8, FF87C8, FF88C8, FF89C8: the code loads each by its
// own lea, 0x6C8(a5) and on)
constexpr int kPlayers = 4;
constexpr uint32_t kPlayer = kVars + 0x6C8, kPlayerSize = 0x100;
constexpr uint32_t Player(int n) {
    return kPlayer + kPlayerSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kInPlay = 0x00;    // byte: 0 not in the game, 1 in it, 2 while knocked about (traced)
constexpr uint32_t kCharacter = 0x03; // byte: 0 Fighter, 1 Cleric, 2 Elf, 3 Dwarf (found choosing each)
constexpr uint32_t kX = 0x08;         // word: the place across, in the stage (found walking right and left)
constexpr uint32_t kY = 0x10;         // word: the place on the floor, up and down (found walking up)
constexpr uint32_t kHealth = 0x50;    // word: hit points, down to 0 (traced while enemies hit: 0x67 down to 0)
constexpr uint32_t kHealthMax = 0x52; // word: what they start at (the character's level's)
constexpr uint32_t kScore = 0x80;     // long: experience, BCD (the panel's XP: poked); 0C3790 adds an enemy's
constexpr uint32_t kSilver = 0x84;    // long: silver pieces, BCD (the panel's SP: poked)
constexpr uint32_t kLevel = 0x90;     // byte: the level (the panel's L, and the characters' files)

} // namespace cps2recomp::ddtod
