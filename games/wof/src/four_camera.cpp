// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the camera follows it too.
//
// The camera (0186AC, each frame) follows the players by their x (01882C) and their y (018728): the three's, given in
// D1-D3 to 0187B4 (the largest and the least of those in the game: D0, D1) or to 018760 (the middle of those two: D0),
// each a jump by the three bits of who is in the game (A5-3E). With the fourth in, both are worked out here of all
// four, the fourth's x or y as its caller asks (01873C: y; 018846, 018860: x).
#include "four.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    // The largest and the least of those in the game; false when the fourth is not in it (the game's own then)
    bool Extremes(M68K &c, int16_t &most, int16_t &least) {
        if (!FourthIn()) {
            return false;
        }
        const uint32_t field = (Ram32(c.a[7]) & 0xFFFFFF) == 0x01873C ? 8 : 4;
        const int16_t at[4] = {static_cast<int16_t>(c.d[1]), static_cast<int16_t>(c.d[2]), static_cast<int16_t>(c.d[3]),
                               static_cast<int16_t>(Ram16(kFourth + field))};
        const uint8_t in = Ram8(kMaskIn);
        most = least = at[3];
        for (int p = 0; p < 3; p++) {
            if (in & (1 << p)) {
                most = std::max(most, at[p]);
                least = std::min(least, at[p]);
            }
        }
        return true;
    }
    bool MostLeastFour(M68K &c) { // 0187B4
        int16_t most, least;
        if (!Extremes(c, most, least)) {
            return false;
        }
        SetLow16(c.d[0], static_cast<uint16_t>(most));
        SetLow16(c.d[1], static_cast<uint16_t>(least));
        Return(c);
        return true;
    }
    bool MiddleFour(M68K &c) { // 018760
        int16_t most, least;
        if (!Extremes(c, most, least)) {
            return false;
        }
        // (as the game's: add.w, then lsr.w #1)
        const auto sum = static_cast<uint16_t>(static_cast<uint16_t>(most) + static_cast<uint16_t>(least));
        SetLow16(c.d[0], most == least ? static_cast<uint16_t>(most) : static_cast<uint16_t>(sum >> 1));
        Return(c);
        return true;
    }
} // namespace

void RegisterFourCamera() {
    AddHook(HookAt(0x0187B4), "MostLeastFour", MostLeastFour);
    AddHook(HookAt(0x018760), "MiddleFour", MiddleFour);
}

} // namespace cps2recomp
