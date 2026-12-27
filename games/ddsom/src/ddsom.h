// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dungeons & Dragons: Shadow over Mystara (ddsomu, USA 960619): names for what is known of the game's memory, with how
// each was found (PROGRESS.md has more). The game keeps its variables at A5 = FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::ddsom {

constexpr uint32_t kVars = 0xFF8000; // A5

// --- The show (the attract), run by the first task the board starts (011B16, its loop 0133FE): a record at A5-7190
// (FF0E70) whose +0 is 2 once the board's start is over, +1 the part of the show (a step of two, the table at 01345C)
// and +2 the part's own step (0 while it sets itself up). After the last part (12) the show begins again at 2. Found
// with --trace over two loops and pictures of each part.
constexpr uint32_t kShow = kVars - 0x7190, kShowPart = kShow + 1, kShowPartStep = kShow + 2;
constexpr uint8_t kShowFirst = 0x02, kShowEnd = 0x14;
enum class ShowPart { Other, Story, Title, Demonstrations, Scores, Notices };
constexpr ShowPart Part(uint8_t part) {
    switch (part) {
    case 0x02: return ShowPart::Story;                       // the dragon's hoard, and the adventurers
    case 0x04: case 0x0E: return ShowPart::Title;            // the title, then demonstrations and the characters' files
    case 0x0C: return ShowPart::Title;                       // the title over the moon
    case 0x0A: return ShowPart::Demonstrations;              // demonstrations and the characters' files, no title
    case 0x06: return ShowPart::Scores;                      // the ranking
    case 0x08: case 0x10: case 0x12: return ShowPart::Notices; // QSound's, the FBI's, the parental advisory
    default: return ShowPart::Other;
    }
}
constexpr uint8_t kShowTitle = 0x04;

// --- The game: A5+2C is the part a game is in (0 none: the show; 4 the choice of characters, 8 a stage's start, 0C
// playing it), the same for the show's demonstrations; A5+30 is 1 from a player's Start to the game over, and 0 in the
// demonstrations (found as the one byte that is 0 all through the show and set all through a game)
constexpr uint32_t kPhase = kVars + 0x2C, kGameOn = kVars + 0x30;
constexpr uint8_t kPhasePlaying = 0x0C;
// The time a stage has been played (word, frames): 01C6AA counts it up each frame of play (to FFFF at most), and a
// stage that takes too long shows HURRY UP and how long is left, worked out from it (found as the word that went up 500
// over the 500 frames the countdown went from 00:45 to 00:37); cleared as a stage begins (020ADE)
constexpr uint32_t kStageTime = kVars + 0x54;
constexpr uint32_t kStageTimeCount = 0x01C6AA, kStageTimeCounted = 0x01C6AE;

// --- Coins: four chutes, a record of 0x10 bytes each from A5+44E, the credits at +2 (byte, at most 9: found from dumps
// after one, two and three coins)
constexpr uint32_t kChutes = kVars + 0x44E, kChuteSize = 0x10;
constexpr uint32_t kCredits = kChutes + 0x2; // (the first chute's: all players' with one chute)

// --- The settings as the game uses them, copied from the settings memory's record (A5-6272, FF1D8E; kept twice in the
// settings memory, at bytes 00 and 30) by 02D164 at the board's start (called at 0004FA, and by the first task, 011B4C and
// 011C88); its rts is 02D2D4. The test menu (Configuration) has System (coin mode, chute type, continue, monitor, demo
// sound, sound mode) and Game (difficulty).
constexpr uint32_t kSetCoin = kVars + 0x1C;       // (hex) 00-08 one coin for one to nine credits; 09-10 two to nine coins a
                                                  // credit; 11 two to start, one to continue; 12 free play (00; stepped
                                                  // through in the test menu)
constexpr uint32_t kCoinsWord = kVars + 0x1E;     // word: coins and credits, from the table at 02D1E6 by the coin mode (0101 for free play)
constexpr uint32_t kFreePlay = kVars + 0x25;      // 1 for the coin mode 12 (02D20E)
constexpr uint8_t kSetCoinFreePlay = 0x12;
constexpr uint32_t kSetChutes = kVars + 0x1D;     // the chute type, 0-11 (0: two players, one chute); 02D24C works out from it
constexpr uint32_t kPlayersMore = kVars + 0x20;   // ... players less two (the table at 02D280: 0, 1 or 2),
constexpr uint32_t kChuteKind = kVars + 0x21;     // ... the chutes (the table at 02D268: 0 one, 1 two, 2 three, 3 four)
constexpr uint32_t kChuteMulti = kVars + 0x22;    // ... and single or multi (1)
constexpr uint32_t kSetContinue = kVars + 0x23;   // 0 off, 1 on (1; 1 for the coin mode 11, 02D21C)
constexpr uint32_t kSetFlip = kVars + 0x26;       // monitor: 0 normal, 1 flipped (00090A)
constexpr uint32_t kSetDemoSound = kVars + 0x27;  // 0 off, 1 on (1)
constexpr uint32_t kSetSound = kVars + 0x28;      // 0 stereo (QSound), 1 mono (00068E)
constexpr uint32_t kSetDifficulty = kVars + 0x2A; // 0-7: the test menu's 1-8 (3); read by 01F2C0

// --- The players: four records of 0x200 bytes from A5+5DE (FF85DE, FF87DE, FF89DE, FF8BDE: the code loads the first by
// its own lea, 0x5DE(a5), well over a hundred times)
constexpr int kPlayers = 4;
constexpr uint32_t kPlayer = kVars + 0x5DE, kPlayerSize = 0x200;
constexpr uint32_t Player(int n) {
    return kPlayer + kPlayerSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kInPlay = 0x00;     // byte: 0 not in the game, 1 in it, 2 while knocked about (traced)
constexpr uint32_t kHealthMax = 0x60;  // word: the most hit points (the character's level's)
constexpr uint32_t kHealth = 0x62;     // word: hit points, down to 0 (traced while enemies hit; +64 follows it slowly, the
                                       // red of the bar)
constexpr uint32_t kScore = 0x110;     // long: experience, BCD (the panel's XP: poked)
constexpr uint32_t kSilver = 0x114;    // long: silver pieces, BCD (the panel's SP: poked)

} // namespace cps2recomp::ddsom
