// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz & Dragons: where the game keeps what the port's sources read and change (PROGRESS.md says how each was found). The program was
// written in C: what a routine is given is on the stack, above the place it returns to.
#pragma once

#include "game.h"
#include "lift.h"

#include <cstdint>

namespace cps2recomp::qad {

// The board's tests and its warnings are over, and the show begins with the story (a Start is taken from then on)
constexpr uint32_t kBootFrames = 930;

// --- the board's settings, as the game keeps them from its start on ---

// Free play (word: not 0), and the byte that tells the rest of the program (1); the attract mode's sound, and whether a game can be
// gone on with (bytes)
constexpr uint32_t kFreePlay = 0xFFE960, kFreePlayToo = 0xFFE029, kDemoSound = 0xFFE95B, kContinue = 0xFFE95C;

// --- what the game is doing ---

// A player's game is on (byte: 0 in the show and its demonstrations)
constexpr uint32_t kGameOn = 0xFFE01B;
inline bool GameOn() {
    return Ram8(kGameOn) != 0;
}
// The board being played (byte: 0 to 8), the last one finished (byte: FF, none), and the place on it (byte)
constexpr uint32_t kBoard = 0xFFE024, kBoardDone = 0xFFE025, kPlace = 0xFFE026;
constexpr int kBoards = 9;
// A question is being asked (byte), and the right one of its answers (byte: 0 to 3)
constexpr uint32_t kAsking = 0xFFE005, kRightAnswer = 0xFFE004;
// Somebody has answered it (byte: bits 3 and 4)
constexpr uint32_t kAnswered = 0xFFE000;
// How many right answers the opponent still takes (word)
constexpr uint32_t kNeeded = 0xFFE964;

// --- the players (words, player 1's then player 2's) ---

constexpr uint32_t kPlayerState = 0xFFE22C; // 0: not there; 3: plays
constexpr uint32_t kVitality = 0xFFE476;
constexpr uint32_t kScore = 0xFFE466; // (longs)

// --- places in the program ---

// The show's parts, each a routine its loop calls: the loop, from its first part's call on (kShowParts to kShowEnd), and before it the
// pages nobody chose to see (kShowPages: the picture has just been cleared)
constexpr uint32_t kShowPages = 0x0031BC, kShowParts = 0x0032BE, kShowEnd = 0x0032EE;
constexpr uint32_t kStory = 0x0162AA, kTitle = 0x008294, kHowToMove = 0x014EC0, kRanking = 0x0133C0, kHeroes = 0x016B2A, kHowToAnswer = 0x01568E;
// 0094C2: a game is played: the choice of hero, then the boards. 00C820: the board to play is known. 00C946: it is seen
constexpr uint32_t kGameBegins = 0x0094C2, kBoardKnown = 0x00C820, kBoardSeen = 0x00C946;
// 007C16 waits as many frames as it is told (a word, at A6 + 8 from kWaiting on); 00AECA moves and draws the heroes and the dice
constexpr uint32_t kWaiting = 0x007C4C, kObjectsTurn = 0x00AECA;
// 000596: a question is asked, of a category (the byte at SP + 4; FF: any), with so many answers (SP + 5)
constexpr uint32_t kQuestion = 0x000596;
// 0122B2: an opponent's next question. 000E44: a player has not answered; D5: the frames to the next light of the clock
constexpr uint32_t kNextQuestion = 0x0122B2, kNoAnswerYet = 0x000E44;
// 006616: a player (the word at SP + 4) loses one of his vitality; D0: what is left
constexpr uint32_t kLosesVitality = 0x006616;
// 002836: the die is thrown; D3 (byte): what it shows, 1 to 6
constexpr uint32_t kDieThrown = 0x002836;

// --- the boards ---

// Each board's places (longs), eight bytes a place: who is there, how strong, where it is, where the camera is then (bytes 4 and 5, in
// tiles of 16), and the next place (FF: the board's end) or the two next. How many each has (bytes). And how far its background is from
// it (words: down, across)
constexpr uint32_t kPlacesOf = 0x0228F4, kPlaceSize = 8, kPlaceCount = 0x022918, kBackgroundOf = 0x0230FA;
// The scroll screens' places, twice (the ones shown, and the ones to come): across and down, the second screen's at 4, the third's at 8;
// and where the camera is for the third, before it is halved (words)
constexpr uint32_t kScrollShown = 0xFF00BA, kScrollToCome = 0xFFE488, kBackground = 0xFFE4C0;

// --- pictures ---

// The objects' list and their colours (video RAM)
constexpr uint32_t kObjectList = 0x902000, kObjectColours = 0x914000;
// Lists of pictures on the second scroll screen (longs), the opponents' from kOpponents on. A picture is blocks of eight bytes, up to a 0:
// a byte (1: tiles in a row), how many (down, across: a digit each), its place in it (two bytes), its colours (8000, their slot, the
// set) and its first tile
constexpr uint32_t kPictures = 0x0191A6, kOpponents = 10;
constexpr int kOpponentCount = 50;
// Colours: sets of sixteen, three digits each (24 bytes); the objects' and the second scroll screen's
constexpr uint32_t kObjectSets = 0x01A0A6, kScrollSets = 0x01AB86, kSetSize = 24;
// What moves on a board: records of twelve bytes: its script, its frames (a table of longs), its objects. A frame is six bytes an
// object, up to a 0: the tile (8000: seen every other frame), its place (two bytes), its size, its attributes (80: in his own colours)
constexpr uint32_t kThings = 0x023298, kThingSize = 12, kHeroThings = 5;

} // namespace cps2recomp::qad
