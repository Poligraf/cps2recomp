// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Gulun.Pa! (Capcom, a prototype on the CPS-1): what the game's own sources need to know of its program (addresses in the game's own ROM
// and work RAM, found by reading the translated code and by watching the game run; see PROGRESS.md).
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp {
namespace gulunpa {

// The game keeps its variables from FF8000 (A5)
constexpr uint32_t At(uint32_t offset) {
    return 0xFF8000 + offset;
}

// --- the board and the parts of the game ---

constexpr uint32_t kBootFrames = 200;       // the board's tests are over, and its settings read
constexpr uint32_t kFrames = At(0x4B8);     // (byte) one more each frame, by another task
constexpr uint32_t kFreePlay = At(0x46B);   // not 0: Start needs no coin. Nothing in the program ever sets it
constexpr uint32_t kCredits = At(0x46D);    // (one is taken as a game begins, free or not)
constexpr uint8_t kMostCredits = 9;

constexpr uint32_t kShowOn = At(0x4BD);     // the show is on, or a mode is chosen
constexpr uint32_t kShowPart = At(0x4BC);   // which of its thirteen parts, by fours
constexpr uint32_t kShowBegun = At(0x4AF);  // the part is set up

constexpr uint32_t kChoice = At(0x44FB);    // a mode is chosen: 1 now, 2 done
constexpr uint32_t kModeChosen = At(0x44FA); // 0 alone, 1 against each other, 2 side by side
constexpr uint32_t kControls = At(0x16);     // player 1's, as read this frame: bit 4 the first button
constexpr uint8_t kButton = 0x10;

// --- the players ---

constexpr uint32_t kPlayers = At(0x4432), kPlayerSize = 0x280;
constexpr uint32_t Player(uint32_t n) {
    return kPlayers + kPlayerSize * n;
}
constexpr uint32_t kPlays = 0x00;
constexpr uint32_t kLevel = 0x11;     // from 0 (shown from 1)
constexpr uint32_t kRisesIn = 0x40;   // (word) until a row comes up, and how long that is at this level
constexpr uint32_t kRiseTime = 0xF0;
constexpr uint32_t kNumber = 0x4E;    // (word) 1 or 2
constexpr uint32_t kRising = 0x62;    // (word) a row is on its way
constexpr uint32_t kSquashed = 0x184; // (word) how many rows the other's gauge has pushed up from below
constexpr uint32_t kScore = 0xB4;     // (long)
constexpr uint32_t kTidied = 0x19B;   // how many times the space was tidied up, with its bonus: at every kTidyLevels levels
constexpr int kTidyLevels = 10;
constexpr int kLevels = 99;
constexpr int kBackgroundLevels = 20; // the picture behind, and the music, change every so many levels (as shown, from 1)
constexpr uint32_t kDifficulty = At(0x45F7);  // 0 to 7
constexpr uint32_t kAgainst = At(0x45DE);     // against each other
constexpr uint32_t kSongNow = At(0x45CF);

// The space of each player: rows of twelve bytes, a critter each (its low four bits the colour; 0: none), six across
constexpr uint32_t kSpaces = At(0x99A), kSpaceSize = 0x300, kRowSize = 12, kAcross = 6;
constexpr uint32_t kTopRow = 2, kLastRow = 14; // (rows 0 and 1 are above the picture, and row 15 is the next one to come)

// --- tables of the program ---

constexpr uint32_t kRiseTimes = 0x0064E8, kRiseTimesAgainst = 0x0065B8; // by level (words)
constexpr uint32_t kRiseMore = 0x0064B8;                                 // by difficulty (words)
constexpr uint32_t kFastestLevel = 0x61, kFastestTime = 0x28, kLeastTime = 0x14;
constexpr uint32_t kSongs = 0x002140;   // by level (bytes)
constexpr uint32_t kColours = 0x008612; // 256 colours, 1 to 7, drawn from by a made-up number
constexpr uint8_t kFirstSong = 0x20;

constexpr uint32_t kPressStart = 0x0021E6, kPressStartSecond = 0x002230; // the words that ask player 1 and 2 for Start

// --- where the program is changed ---

constexpr uint32_t kShowTurn = 0x011932;     // a frame of the show
constexpr uint32_t kFirstReady = 0x003B1C;   // player 1's game is set up (A4), and
constexpr uint32_t kSecondReady = 0x003D54;  //   player 2's
constexpr uint32_t kSoundAsked = 0x0047FA;   // a sound is asked for: D0
constexpr uint32_t kFirstSongAsked = 0x003B52, kSecondSongAsked = 0x003D8A; // (where a new game's music is asked from)
constexpr uint32_t kIsItFull = 0x006FA6;     // is a player's (A4) space full to its top?
constexpr uint32_t kColourDrawn = 0x006980;  // a critter of the next row is drawn: D0 (its low byte) the place in the 256
constexpr uint32_t kColourDrawnAgain = 0x006A72; // (the same, for the rows a game begins with)
constexpr uint32_t kCreditsShown = 0x002490, kCreditsShownNext = 0x0024C2, kCreditsShownLess = 0x0024F6; // the credits written
constexpr uint32_t kFirstAsked = 0x0017FA, kSecondAsked = 0x001A50; // the words on the side nobody plays (A0): a coin, or Start
constexpr uint32_t kPicture = 0x006D14;      // draws the picture behind a player (A4), by the level
constexpr uint32_t kGameTurn = 0x001520;     // a frame of a game
constexpr uint32_t kModeTurn = 0x00B1CA;     // a frame of the choice of a mode

inline bool InGame() {
    return Ram8(kShowOn) == 0 && Ram8(Player(0) + kPlays) + Ram8(Player(1) + kPlays) != 0;
}

} // namespace gulunpa
} // namespace cps2recomp
