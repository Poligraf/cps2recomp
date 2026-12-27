// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons' fourth player (four.cpp): the enemies' choice of a player. Most enemies ask one of three routines
// for the player to go for (A1 its record), each looking at the three by name:
//
// - 00C648 (45 callers): the nearest, across (+08) and in depth (+10) added, of those in the game (FF0E47's bits); a
//   tie goes to the later player.
// - 00C700 (11): the nearest in depth of those in play (+00); a tie goes to the earlier.
// - 00C782 (6): one of those in the game at random, by the game's own random numbers (FF0E2E on).
//
// With the fourth in the game each is done for the four, as the game does it for three.
//
// An enemy's check for a player's blow (006990) asks 006DF6 for each of the three by name (D2 the place times 0x100,
// which 006DF6 leaves with the blow's flags when it lands and clears when not); after the third the fourth is asked.
#include "four.h"

#include <cstdlib>

namespace cps2recomp {

namespace {
    using namespace kod;
    using namespace kod::four;

    bool FourthIn() {
        return g_four && (Ram8(kPlaying) & 8) != 0;
    }
    uint16_t Distance(uint32_t player, uint32_t object, bool across) {
        const int depth = std::abs(static_cast<int16_t>(Ram16(player + 0x10) - Ram16(object + 0x10)));
        const int x = across ? std::abs(static_cast<int16_t>(Ram16(player + kX) - Ram16(object + kX))) : 0;
        return static_cast<uint16_t>(x + depth);
    }
    bool Answer(M68K &c, int n) {
        c.a[1] = Player(n);
        Return(c);
        return true;
    }

    bool NearestFour(M68K &c) { // 00C648
        if (!FourthIn()) {
            return false;
        }
        const uint8_t in = Ram8(kPlaying);
        int best = -1;
        uint16_t bestDistance = 0xFFFF;
        for (int n = 0; n < 4; n++) {
            const uint16_t d = (in >> n) & 1 ? Distance(Player(n), c.a[0], true) : 0xFFFF;
            if (best < 0 || d <= bestDistance) {
                best = n;
                bestDistance = d;
            }
        }
        return Answer(c, best);
    }

    bool NearestDepthFour(M68K &c) { // 00C700
        if (!InPlay4()) {
            return false;
        }
        int best = 0;
        uint16_t bestDistance = 0xFFFF;
        for (int n = 0; n < 4; n++) {
            if (Ram8(Player(n) + kInPlay) == 0) {
                continue;
            }
            const uint16_t d = Distance(Player(n), c.a[0], false);
            if (d < bestDistance) {
                best = n;
                bestDistance = d;
            }
        }
        return Answer(c, best);
    }

    bool AnyFour(M68K &c) { // 00C782
        if (!FourthIn()) {
            return false;
        }
        const uint8_t in = Ram8(kPlaying);
        int count = 0;
        for (int n = 0; n < 4; n++) {
            count += (in >> n) & 1;
        }
        const uint16_t random = Ram16(0xFF0E2E);
        SetRam16(0xFF0E2E, static_cast<uint16_t>(random + 0x3987));
        int pick = random % count;
        for (int n = 0; n < 4; n++) {
            if ((in >> n) & 1 && pick-- == 0) {
                return Answer(c, n);
            }
        }
        return Answer(c, 0);
    }

    bool BlowFour(M68K &c) { // 0069FE: the second's blow missed, the third's next
        if (!InPlay4()) {
            return false;
        }
        c.d[2] = (c.d[2] & 0xFFFF0000) | 0x200;
        c.a[2] = Player(2);
        Bsr(c, 0x006DF6);
        if (c.flagZ) {
            c.d[2] = (c.d[2] & 0xFFFF0000) | 0x300;
            c.a[2] = kFourth;
            Bsr(c, 0x006DF6);
            if (c.flagZ) {
                c.a[2] = Player(2);
            }
        }
        c.pc = 0x006A0A;
        return true;
    }
} // namespace

namespace kod::four {
void RegisterTargets() {
    AddHook(0x00C648, "NearestFour", NearestFour);
    AddHook(0x00C700, "NearestDepthFour", NearestDepthFour);
    AddHook(0x00C782, "AnyFour", AnyFour);
    AddHook(0x0069FE, "BlowFour", BlowFour);
}
} // namespace kod::four

} // namespace cps2recomp
