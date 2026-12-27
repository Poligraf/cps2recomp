// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the round where the players fight each other.
//
// Its start (012BDC) keeps the players taking part as a mask at A5+202 (a bit by the place, cleared as one falls:
// 010B96, 0118EE, by its +22) and, with only one, makes the round a lone one (A5+206, 012BF0). It ends when one is
// left or none (00B422), the one standing the winner (00B4C4: A5+204, A5+1FA; its +28 the winner's pose) or, at time
// up, all standing (00B4FA), each a loop of the three's records down from the third's. With four the mask has the
// fourth's bit and one left is any one of four (the loops go from the fourth down: four_rounds.cpp, DownFrom).
#include "four.h"

#include <bit>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    constexpr uint32_t kStanding = kVars + 0x202, kLone = kVars + 0x206;

    bool StartFour(M68K &c) { // 012BE0 (move.b d0,0x202(a5): D0 the three's mask)
        if (!g_four) {
            return false;
        }
        const uint8_t mask = Ram8(kMaskPart) & 0x0F;
        SetRam8(kStanding, mask);
        if (std::popcount(static_cast<unsigned>(mask)) > 1) {
            c.pc = 0x012C36;
            c.cycles += 40;
            return true;
        }
        SetRam8(kLone, 0xFF);
        SetRam16(kVars - 0x1CDE, 0x24);
        uint32_t lone = Record(2);
        for (int p = 0; p < 4; p++) {
            if ((mask >> p) & 1) {
                lone = Record(p);
                break;
            }
        }
        c.a[0] = InRegister(lone);
        c.pc = 0x012C16;
        c.cycles += 60;
        return true;
    }
    // Over when one is left or none
    bool OverFour(M68K &c) { // 00B422
        if (!g_four) {
            return false;
        }
        const uint8_t standing = Ram8(kStanding);
        c.pc = (standing & (standing - 1)) == 0 ? 0x00B43A : 0x00B44A;
        c.cycles += 30;
        return true;
    }
} // namespace

void RegisterFourVersus() {
    AddHook(HookAt(0x012BE0), "StartFour", StartFour);
    AddHook(HookAt(0x00B422), "OverFour", OverFour);
}

} // namespace cps2recomp
