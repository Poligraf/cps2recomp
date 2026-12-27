// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Man: The Power Battle: free play, and the switches the modes need another way. The board reads its DIP switches into
// variables once, as it starts (001344), so what the menu changes later is put in those, every frame.
#include "beat.h"
#include "megaman.h"
#include "state.h"

#ifndef MEGAMAN_SETTINGS_MEMORY // (the CPS-2 release has its own: games/mmancp2u/src/board.cpp)

namespace cps2recomp {

bool ChoicesLeftOut(); // modes.cpp

namespace {
    using namespace megaman;

    // The coin mode, with what the board's start works out from it
    void PutCoinMode(uint8_t mode) {
        const bool freePlay = mode == kCoinModeFreePlay, startTwo = mode == kCoinModeFreePlay - 1;
        SetRam8(kCoinMode, mode);
        SetRam8(kFreePlay, freePlay ? 1 : 0);
        SetRam8(kStartTwo, startTwo ? 1 : 0);
        const uint8_t *entry = ProgramOpcodes(kCoinTable + 2u * mode);
        const uint16_t coins = static_cast<uint16_t>(entry[0] << 8 | entry[1]);
        SetRam16(kCoins1, coins);
        SetRam16(kCoins2, coins);
    }
} // namespace

void BoardFrame(Machine &machine) {
    if (machine.testSwitch || machine.frame < kBootFrames) {
        return;
    }
    // (as 00136E takes it from bank A; a mode of the menu's has no free play)
    uint8_t mode = static_cast<uint8_t>(~machine.dip[0] & 0x1F);
    if (FeatureOn("free_play") && !ChoicesLeftOut()) {
        mode = kCoinModeFreePlay;
    } else if (mode >= kCoinModeFreePlay) {
        mode = 0;
    }
    if (Ram8(kCoinMode) != mode) {
        PutCoinMode(mode);
    }
    // (attract mode with its sound, score attack with no continue; else as the switches are)
    SetRam8(kSetDemoSound, beat::AttractMode() || (machine.dip[2] & 0x02) != 0 ? 1 : 0);
    SetRam8(kSetContinue, !beat::ScoreAttack() && (Ram8(kStartTwo) || (machine.dip[2] & 0x04) != 0) ? 1 : 0);
}

// (nothing kept, and the Board page is game.cfg's)
void BoardState(Archive &) {
}
void RegisterBoard() {
}

} // namespace cps2recomp

#endif
