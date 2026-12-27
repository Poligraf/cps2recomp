// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Battle Circuit (batcir, Europe 970319): names for what is known of the game's memory, with how each was found
// (PROGRESS.md has more). The game keeps its variables at A5 = FF8000 (every task begins with lea $FF8000,a5).
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::batcir {

constexpr uint32_t kVars = 0xFF8000; // A5

// --- The show (the attract), a task of its own (021804): the part it is in is the word A5-27E0 (FF5820), a step of
// four, its table at 021850; each part ends by stepping it (addq #4) and clearing the part's own step, A5-27DE. After
// the last (54) it is 0 for a frame and the show begins again at 4. Found with --trace over two loops, pictures of each
// part and the music each asks for (CPS2RECOMP_SOUNDTRACK_LOG).
constexpr uint32_t kShowPart = kVars - 0x27E0, kShowPartStep = kVars - 0x27DE;
constexpr uint16_t kShowFirst = 0x04, kShowEnd = 0x54, kShowStep = 4;
enum class ShowPart { Other, Story, Title, Demonstrations, Scores, Notices };
constexpr ShowPart Part(uint16_t part) {
    switch (part) {
    case 0x18: return ShowPart::Story;                                // the stolen disk and the bounty hunters, ending on the
                                                                      // title (10 and 14 lead to it)
    case 0x1C: case 0x24: case 0x2C: case 0x34: case 0x3C:            // demonstration fights,
    case 0x44: case 0x48: case 0x50:
    case 0x20: case 0x28: case 0x38: case 0x40: case 0x4C:            // and the heroes' files between them
        return ShowPart::Demonstrations;
    case 0x04: case 0x30: return ShowPart::Scores;                    // the ranking
    case 0x08: case 0x0C: return ShowPart::Notices;                   // Capcom's, QSound's
    default: return ShowPart::Other;
    }
}
// The title: the story's last scene (0CEEB8 draws it, the logo by the region: 003DC4), held for 210 frames before the
// part ends (from about frame 4350 to 4573 of the show)
constexpr uint32_t kTitleDrawn = 0x0CEEB8;

// --- The game: A5-26C7 (FF5939) is the part a game is in: 0 none (the show, its demonstrations too), 4 and 8 the choice of
// heroes, 0C playing (found as the byte that is 0 all through the show and steps as Start begins a game)
constexpr uint32_t kPhase = kVars - 0x26C7;
constexpr uint8_t kPhasePlaying = 0x0C;
// The players in the game, a bit each (A5-275D, FF58A3: 1 for player 1 alone; the demonstrations set it too)
constexpr uint32_t kPlayersIn = kVars - 0x275D;

// The stage's LIMIT TIME: minutes, BCD seconds and frames (A5-22AA, -22A9, -22A8), counted down by 0035B8 each frame
// of play (a frame off, at 3C a second off with sbcd, at 59 a minute off). Found as the byte that went down a BCD step
// each second while the stage was played.
constexpr uint32_t kLimitMinutes = kVars - 0x22AA, kLimitSeconds = kVars - 0x22A9, kLimitFrames = kVars - 0x22A8;
constexpr uint32_t kLimitCount = 0x0035B8;

// --- Coins: four chutes, a record of 0x10 bytes each from A5-2828 (FF57D8): +3 the coins counted towards a credit,
// +6 the coins a credit takes and +7 the credits they give (the words below). The credits are words of their own, A5-279E
// for the first chute (FF5862, at most 9: 00D9A4), then -279C, -279A, -2798; the task that waits for a game (00DADA)
// adds them up. Found from dumps after one and two coins and a Start.
constexpr uint32_t kCredits = kVars - 0x279E;

// --- The settings as the game uses them, copied from the settings memory's record (A5-7F8C, FF0074; kept twice in the
// settings memory, at bytes 00 and 30) by 013990 at the board's start, the copy ending at 013B7C (rts). Each variable
// found by stepping its option in the test menu (Configuration: System and Game) and comparing memory, the values'
// names read from the test menu. The board's own as it left the factory in brackets.
constexpr uint32_t kSettingsCopied = 0x013B7C;
constexpr uint32_t kSetCoin = kVars - 0x2749;      // the coin mode, doubled (record +1F): 00-10 one coin for one to nine
                                                   // credits, 12-20 two to nine coins a credit, 22 two to start and one to
                                                   // continue, 24 free play (00)
constexpr uint32_t kFreePlay = kVars - 0x275E;     // 1 for the coin mode 24 (013B32); the credit task tests it
constexpr uint8_t kSetCoinFreePlay = 0x24;
constexpr uint32_t kCoinsWord[4] = {kVars - 0x2822, kVars - 0x2812, kVars - 0x2802, kVars - 0x27F2}; // each chute's coins and
                                                   // credits, from the table at 013D86 by the coin mode (0101 for free play)
constexpr uint32_t kSetChutes = kVars - 0x273A;    // the chute type, 0-7 (record +26): 0 two players one chute, 1 two two
                                                   // single, 2 two two multi, 3 four one, 4 four two single, 5 four two
                                                   // multi, 6 four four single, 7 four four multi (1)
constexpr uint32_t kSetContinue = kVars - 0x2754;  // record +23: 0 off, 1 on (1)
constexpr uint32_t kSetFlip = kVars - 0x2759;      // the monitor, record +21: 0 normal, 1 flipped (0)
constexpr uint32_t kSetDemoSound = kVars - 0x2755; // record +22: 0 off, 1 on (1)
constexpr uint32_t kSetSound = kVars - 0x2743;     // record +24: 1 stereo (QSound), 0 mono (1)
constexpr uint32_t kSetLanguage = kVars - 0x273B;  // record +25: 0 English (0)
constexpr uint32_t kSetDifficulty = kVars - 0x2745; // record +20: 0-7, the test menu's 1-8 (3)
constexpr uint32_t kSetExtend = kVars - 0x2747;    // record +1C: 0-2 one extra life only, at 500,000, 800,000 or 1,200,000;
                                                   // 3 at 500,000 and every 600,000; 4 every 800,000; 5 at 1,200,000 and
                                                   // every 1,000,000; 6 at 1,500,000 and every 1,200,000; 7 none (7)
constexpr uint32_t kSetLives = kVars - 0x2746;     // the test menu's Number of players (lives) at the start and at a
                                                   // continue, record +1A: 0 1/2, 1 2/3, 2 3/4, 3 5/6, 4 1/1, 5 2/2, 6 3/3,
                                                   // 7 5/5 (5)

// --- The players: four records of 0x140 bytes from FF8268 (+02 the player's number: 0, 1, 2, 3, set as a game begins)
constexpr int kPlayers = 4;
constexpr uint32_t kPlayer = 0xFF8268, kPlayerSize = 0x140;
constexpr uint32_t Player(int n) {
    return kPlayer + kPlayerSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kHealthMax = 0x4E; // word: full health (0x48, 0x60 or 0x78: 00D41C sets it, +82 and +84 with it)
constexpr uint32_t kHealth = 0x82;    // word: health, 0x0C off a hit (0049D0; traced while enemies hit), down to 0
constexpr uint32_t kHealthShown = 0x84;
constexpr uint32_t kScore = 0xC2;     // long: the score, BCD (found by its value, 194100, on the screen)

} // namespace cps2recomp::batcir
