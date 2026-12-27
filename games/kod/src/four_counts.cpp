// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons' fourth player (four.cpp): the count of players in play. All over, the game adds up the three
// records' +00 (1 in play) into a register (add.b of the first's, the second's and the third's), and goes by it: whether
// any is in play, how many enemies and how hard, a table of the count's entries. The fourth's is added, the count kept
// to three as the board's highest (tables made for 0-3 go no further): the count with the fourth alone in play is 1.
#include "four.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace kod;
    using namespace kod::four;

    // add.b -0x6BA6(a5),dN: the instruction after it (found from the listing: every such read after the second's), and N
    struct Count {
        uint32_t address;
        uint8_t reg;
    };
    constexpr Count kCounts[] = {
        {HookAt(0x009C82), 0}, {HookAt(0x009F3E), 0}, {HookAt(0x00C70C), 0}, {HookAt(0x00D074), 4},
        {HookAt(0x01A572), 0}, {HookAt(0x01A6F4), 0}, {HookAt(0x01AAA0), 0}, {HookAt(0x01AE46), 0},
        {HookAt(0x0203A8), 0}, {HookAt(0x0241F4), 0}, {HookAt(0x024222), 0}, {HookAt(0x024258), 0},
        {HookAt(0x02724E), 0}, {HookAt(0x02D0C0), 0}, {HookAt(0x030172), 0}, {HookAt(0x031316), 0},
        {HookAt(0x0315F6), 0}, {HookAt(0x0316B2), 0}, {HookAt(0x036CC6), 0}, {HookAt(0x038C58), 0},
        {HookAt(0x03B860), 0}, {HookAt(0x03B99C), 0}, {HookAt(0x047438), 0}, {HookAt(0x04B988), 1},
        {HookAt(0x053036), 0}, {HookAt(0x0551CE), 0}, {HookAt(0x055440), 0}, {HookAt(0x0561A0), 0},
        {HookAt(0x068306), 0}, {HookAt(0x068396), 0}, {HookAt(0x068402), 1}, {HookAt(0x0689D4), 1},
        {HookAt(0x069A4E), 7},
    };

    bool CountFour(M68K &c) {
        if (!InPlay4()) {
            return false;
        }
        for (const Count &count : kCounts) {
            if (count.address == c.pc) {
                const uint8_t v = static_cast<uint8_t>(std::min<unsigned>((c.d[count.reg] & 0xFF) + 1, 3));
                SetByte(c, count.reg, v);
                break;
            }
        }
        return false;
    }
} // namespace

namespace kod::four {
void RegisterCounts() {
    for (const Count &count : kCounts) {
        AddHook(count.address, "CountFour", CountFour);
    }
}
} // namespace kod::four

} // namespace cps2recomp
