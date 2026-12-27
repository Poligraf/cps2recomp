// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons' fourth player (four.cpp has how it is made): what its sources share.
#pragma once

#include "hook_calls.h"
#include "kod.h"
#include "lift.h"

#include <vector>

namespace cps2recomp::kod::four {

// Whether four play (the Board page's Players): kFourOn, changed only between games, read into this before every frame
inline bool g_four = false;

// The fourth record: where the game's own place for it would be (the three's +44 and 300 reach it: an attack's player is
// found as FF125A + its place times 100). The three objects of 0x80 the game kept there (00D692: what each player's
// attack hits with) are put in spare RAM, with a fourth.
constexpr uint32_t kFourth = 0xFF155A;
constexpr uint32_t kSpare = 0xFFF000;           // FFF000-FFFFFF: the code names nothing from A5+6200 on
constexpr uint32_t Companion(int n) { return kSpare + static_cast<uint32_t>(n) * 0x80; } // (four of 0x80)
constexpr uint32_t kSlot4 = kSpare + 0x200;     // the fourth's coin slot record (0x10, as FF1066's)
constexpr uint32_t kIn4 = kSpare + 0x210;       // its controls (the stick and buttons in bits 0-5, its coin 6, Start 7,
constexpr uint32_t kIn4Before = kSpare + 0x211; // pressed as 1), the frame before's,
constexpr uint32_t kIn4Play = kSpare + 0x212;   // and the copy of the frame's start for play (as FF0E20-22),
constexpr uint32_t kIn4PlayBefore = kSpare + 0x213; // ... and its frame before (as FF0E24-26)
constexpr uint32_t kCalled = kSpare + 0x220;    // a byte for each place a hook runs the game's code for it (RunFor4)
constexpr uint32_t kFourOn = kSpare + 0x230;    // byte: four play on (kept with the state, as all of this)
constexpr uint32_t kOwn = kSpare + 0x240;       // more of the fourth's own (four_*.cpp)

constexpr uint32_t kTaskFour = 0xFF0080;        // the task that runs its panel (the three's: FF0050-70)
constexpr uint32_t kCurrentTask = 0xFF0106;     // long: the running task's record
constexpr uint32_t kFreeStacks = 0xFF010A;      // long: the tasks' free stacks

inline bool IsFourth(uint32_t a) {
    return (a & 0xFFFFFF) == kFourth;
}
inline bool InPlay4() {
    return g_four && Ram8(kFourth + kInPlay) != 0;
}
inline uint32_t Record(int n) {
    return Player(n);
}
// The record's coin slot record: its own, or the first's when one slot is shared (+C)
inline uint32_t SlotOf4() {
    return Ram8(Slot(0) + 0x0C) != 0 ? Slot(0) : kSlot4;
}

// The game's code run for the fourth, A0 (or another address register) the fourth record
inline Flags CallFor4(M68K &c, uint32_t address, int reg = 0) {
    return CallKeeping(c, address, [&] { c.a[reg] = kFourth; });
}
inline bool RunFor4(M68K &c, uint32_t n, uint32_t routine) {
    return RunAsBsr(c, kCalled + n, routine);
}

void RegisterPlay();
void RegisterCounts();
void RegisterTargets();
void RegisterBlows();
void RegisterToken();
void RegisterStages();
void RegisterRest();
void TokenPens();
void MakeSlabs(std::vector<uint8_t> &graphics);
void RegisterPanels();
void PanelsNewFourth();

} // namespace cps2recomp::kod::four
