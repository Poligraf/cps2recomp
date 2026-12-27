// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Strider (strider, USA, B-Board 89624B-2): names for what is known of the game's memory, with how each was found (PROGRESS.md has
// more). The game's base register A5 is FF8000. It runs its parts as tasks (16 records of 10 bytes from FF0000): 004E0E the
// show, and the title with a credit in; 00CBFA who starts; 0024B4 a stage of a game; 002E1C what comes after a life or a stage.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::strider {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// The board's memory test is over and its show has begun by this frame (its first task is begun at 210)
constexpr uint32_t kBootFrames = 240;
// The title is whole on the screen in the opening, the first part of the show, by this one
constexpr uint32_t kTitleFrame = 500;

// Credits (word, 9 at the most: 00CB12). The switches are read in every blank (0009CC), free play among them.
constexpr uint32_t kCredits = At(-0x73AA);

// --- what the game is doing ---

// A game is on (byte: set as Start is taken, 00CCA4; 0 again at its end, 002F14), and which player's turn it is (byte)
constexpr uint32_t kGameOn = At(-0x737C), kTurn = At(-0x737E);
// The show's three parts, a routine each (004E28): the opening, a demonstration, the ranking
constexpr uint32_t kOpening = 0x004F3E, kDemonstration = 0x00501C, kRanking = 0x0053D2;
// A stage's step (word; 0024E4's table): 0 it is set up, 2 its scene, 4 it is played, 6 its end
constexpr uint32_t kStep = At(-0x73EE);
constexpr uint16_t kStepPlay = 4;
// 00258C: a game's first stage is set, a block past where the board's own choice of a stage and a place in it (in its test, by
// its switches: 002540) puts them: the stage (byte, 0 to 4: 3 is played before 2), the place (byte: 0 its start, with its
// scene), and two more for a place past the first
constexpr uint32_t kStageSet = 0x00258C;
constexpr uint32_t kStage = At(-0x734E), kPlace = At(-0x7332), kPlaceSet = At(-0x7346), kPlaceKind = At(-0x7324);
// (the other player's record, with the same in it, is this much further on)
constexpr uint32_t kOtherPlayer = 0x100;

// The player whose turn it is: lives (byte), how much health he has at the most (byte, 3 to 5) and how much of it he has lost (byte),
// the same shown (a byte each: 81 there, 80 lost), his score (BCD long); the stage's time (word, seconds) and what is left of
// the second (byte, frames)
constexpr uint32_t kLives = At(-0x7358), kHealthMost = At(-0x7331), kHealthLost = At(-0x730A), kHealthShown = At(-0x731A);
constexpr uint32_t kScore = At(-0x734A), kTime = At(-0x7096), kSecond = At(-0x7337);

// --- objects: one shape for all ---

constexpr uint32_t kPlayer = At(-0x6F36);
constexpr uint32_t kThere = 0x00, kSeen = 0x01, kState = 0x02; // bytes: it is there; it is drawn; 2 it is about, 4 it is hit or over
constexpr uint32_t kBox = 0x07;                                // byte: which box it has (6 bits), 80 it cannot be hit now
constexpr uint32_t kX = 0x08, kY = 0x0C;                       // words, up is more
constexpr uint32_t kFrame = 0x12;                              // word: the frame it shows, from its base
constexpr uint32_t kBase = 0x1A;                               // long: what its frames and boxes are places from
constexpr uint32_t kHits = 0x1E;                               // byte: how many it has taken
constexpr uint32_t kBoxes = 0x28;                              // word: its boxes, from its base
// The camera (words: across and up)
constexpr uint32_t kCameraX = At(-0x700C), kCameraY = At(-0x7008);
// An object is drawn at kFloorLine - its y down, the camera's taken off
constexpr int kFloorLine = 240;

// --- the hit tests ---

// 00822E: the player (A0) against something that hurts (A3), bodies both. 008174: his sword or what helps him (A0) against
// something it can hit (A3). A box is four signed bytes: its middle from the object's place, half its width, half its height.
constexpr uint32_t kBodyTest = 0x00822E, kSwordTest = 0x008174;
// Where either ends when the two do not touch
constexpr uint32_t kNotTouched = 0x008228;
// Where the second one's hits are given out, by what is hit (A3)
constexpr uint32_t kSwordHits1 = 0x008C64, kSwordHits2 = 0x008CD8, kSwordHits3 = 0x008EA2, kSwordHits4 = 0x008F9E;

// 010A3C: the player's turn to run
constexpr uint32_t kPlayerRuns = 0x010A3C;

// --- the drawing ---

// 06F3F0 draws every object, a routine a list: Strider (06F4C0) and what is with him (06F4C8), the lists of objects, by the four
// kinds of frame there are, and the panel's
constexpr uint32_t kStriderDrawn = 0x06F4C0, kStriderDone = 0x06F4C8;
constexpr uint32_t kListDrawn1 = 0x06F77E, kListDrawn2 = 0x06F78C, kListDrawn3 = 0x06F79E, kListDrawn4 = 0x06F7AC;
constexpr uint32_t kPanelDrawn1 = 0x005F72, kPanelDrawn2 = 0x005E0A, kPanelDrawn3 = 0x005EAC, kPanelDrawn4 = 0x0060EE;

} // namespace cps2recomp::strider
