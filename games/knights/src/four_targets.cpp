// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round's fourth player (four.cpp): the enemies' choice of a player. All of it is in a few routines that
// look at the three by name (the nearest, one at random, the first within reach, another than the last...) and give the
// one they choose in A6, and in the enemy's +A0 and +A7 (his place). With four playing, the fourth stands in for the
// third while one of them runs, when the third is out or further from the enemy than he is: the nearest of the four is
// then the nearest of the three.
//
// After them, the bosses and things that look at each of the players by name: the fourth is looked at where the third is.
#include "four.h"

#include <algorithm>
#include <cstdlib>

namespace cps2recomp {

namespace {
    using namespace knights;
    using namespace knights::four;

    bool g_choosing = false; // (within a hook only)

    void SwapRecords() {
        for (uint32_t at = 0; at < kPlayerSize; at += 4) {
            const uint32_t t = Ram32(kThird + at);
            SetRam32(kThird + at, Ram32(kHome + at));
            SetRam32(kHome + at, t);
        }
    }
    int Distance(uint32_t a, uint32_t b) {
        const auto far = [&](uint32_t at) { return std::abs(static_cast<int16_t>(Ram16(a + at)) - static_cast<int16_t>(Ram16(b + at))); };
        return far(kX) + far(kDepth);
    }

    bool Chooses(M68K &c) {
        if (!In4() || g_choosing || g_swapped) {
            return false;
        }
        const uint32_t enemy = c.a[0] & 0xFFFFFF;
        const bool third = (Ram8(kThird) & 1) != 0, fourth = (Ram8(kHome) & 1) != 0;
        if (!fourth && (third || Ram8(kThird) != 0)) {
            return false;
        }
        if (third && fourth && Distance(enemy, kThird) <= Distance(enemy, kHome)) {
            return false;
        }
        g_choosing = true;
        SwapRecords();
        Bsr(c, c.pc);
        SwapRecords();
        g_choosing = false;
        for (const int reg : {4, 6}) {
            if ((c.a[reg] & 0xFFFFFF) == kThird) {
                c.a[reg] = 0xFF000000 | kHome;
            }
        }
        if (Ram16(enemy + kTarget) == static_cast<uint16_t>(kThird) && IsFourth(c.a[6])) {
            SetRam16(enemy + kTarget, static_cast<uint16_t>(kHome));
        }
        Return(c);
        return true;
    }

    // 004148: the enemy turns on whoever hit him (+1C his place, +6E his record)
    bool TurnsOn(M68K &c) {
        const uint32_t enemy = c.a[0];
        if (!g_four || Ram8(enemy + 0x1C) != 2 || Ram16(enemy + 0x6E) != static_cast<uint16_t>(kHome)) {
            return false;
        }
        SetRam8(enemy + 0xA7, 2);
        SetRam16(enemy + kTarget, static_cast<uint16_t>(kHome));
        c.a[6] = 0xFF000000 | kHome;
        Return(c);
        return true;
    }

    int16_t Word(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    void GoesFor(uint32_t enemy, uint32_t record) {
        SetRam16(enemy + kTarget, static_cast<uint16_t>(record));
        SetRam8(enemy + 0xA7, 2);
        SetRam8(enemy + 0x1C, 2);
    }
    // 02F394, 03A5AE: a boss turns back when a player is 0x60 past him
    bool PastHim(M68K &c) {
        if (!Playing4() || static_cast<int16_t>(Word(kHome + kX) - 0x60 - Word(c.a[0] + kX)) < 0) {
            return false;
        }
        c.pc = c.pc == 0x02F394 ? 0x02F534 : 0x03A764;
        return true;
    }
    // 03BFD6: a boss's leaps at the players in turn, the last at the third: at the fourth one time in two, or if he is alone
    bool LeapsAt(M68K &c) {
        if (!Playing4() || ((Ram8(kThird) & 1) != 0 && (Ram8(0xFFA410) & 1) != 0)) {
            return false;
        }
        GoesFor(c.a[0], kHome);
        c.a[6] = 0xFF000000 | kHome;
        c.pc = 0x03BDB6;
        return true;
    }
    // 03C068: the player with the most points (D1-D3), who he goes for (03C0AE: the third)
    bool MostPoints(M68K &c) {
        if (Playing4()) {
            c.d[3] = std::max(c.d[3], Ram32(kHome + kScore));
        }
        return false;
    }
    bool MostPointsThird(M68K &c) {
        if (!Playing4() || ((Ram8(kThird) & 1) != 0 && Ram32(kThird + kScore) >= Ram32(kHome + kScore))) {
            return false;
        }
        GoesFor(c.a[0], kHome);
        c.a[6] = 0xFF000000 | kHome;
        c.pc = 0x03C0C2;
        return true;
    }
    // 04786E: a boss's blades, shared among those in the game: 0479A2 for each blade (A2 whose, D4 which, D5 how it turns, D3 how
    // many players less one)
    bool Blades(M68K &c) {
        if (!In4()) {
            return false;
        }
        struct Blade {
            int8_t whose, which, turn;
        };
        static constexpr Blade kBlades[4][6] = {{{0, 0, 0}, {0, 1, 8}, {0, 2, -8}, {-1, 0, 0}, {-1, 0, 0}, {-1, 0, 0}},
                                                {{0, 0, 8}, {0, 3, -8}, {1, 1, -0x10}, {1, 2, 0x10}, {-1, 0, 0}, {-1, 0, 0}},
                                                {{0, 2, 0x10}, {0, 3, -0x10}, {1, 4, 0x18}, {1, 0, 8}, {2, 1, -8}, {2, 5, -0x18}},
                                                {{0, 2, 0x10}, {1, 3, -0x10}, {1, 4, 0x18}, {2, 0, 8}, {3, 1, -8}, {0, 5, -0x18}}};
        uint32_t in[4];
        int count = 0;
        for (int n = 0; n < 4; n++) {
            if (n == 3 || (Ram8(kWhoIn) >> n & 1) != 0) {
                in[count++] = Record(n);
            }
        }
        for (const Blade &blade : kBlades[count - 1]) {
            if (blade.whose >= 0) {
                CallKeeping(c, 0x0479A2, [&] {
                    c.a[2] = 0xFF000000 | in[blade.whose];
                    c.d[3] = static_cast<uint32_t>(std::min(count, 3) - 1);
                    c.d[4] = static_cast<uint32_t>(static_cast<int32_t>(blade.which));
                    c.d[5] = static_cast<uint32_t>(static_cast<int32_t>(blade.turn));
                });
            }
        }
        Return(c);
        return true;
    }
    // 05417E, 05A8C6: a thing looks for a player's blow on it (A6 him, A2 his blow; +1C his place)
    bool Struck(M68K &c) {
        const bool first = c.pc == 0x05417E;
        if (!Playing4() || (first && Ram8(kHome + 0x1F) != 0)) {
            return false;
        }
        const Kept kept(c);
        const uint32_t pc = c.pc;
        c.a[6] = 0xFF000000 | kHome;
        c.a[2] = 0xFF000000 | kHomeBlow;
        Bsr(c, first ? 0x054236 : 0x05A934);
        if (c.flagZ) {
            kept.Put(c);
            c.pc = pc;
            return false;
        }
        SetRam8(c.a[0] + 0x1C, 2);
        c.pc = first ? 0x0541AE : 0x05A8E6;
        return true;
    }
    // 05A068: a spear from the right, for the first of the players who faces it
    bool Faces(M68K &c) {
        const auto faces = [](uint32_t record) { return Ram8(record) != 0 && Ram8(record + 0x1F) == 0; };
        if (!g_four || faces(kThird) || !faces(kHome)) {
            return false;
        }
        c.a[3] = 0xFF000000 | kHome;
        c.pc = 0x05A07A;
        return true;
    }
    // 05A57E: a player down (+02: 4) brings something sooner
    bool AnyDown(M68K &c) {
        if (!Playing4() || Ram8(kHome + 2) != 4) {
            return false;
        }
        c.pc = 0x05A592;
        return true;
    }
    // 05E71A: a thing goes when the one it is with (A2) is a player's
    bool WithHim(M68K &c) {
        if (!Playing4() || Ram8(kHome + 0x67) == 0 || static_cast<uint16_t>(c.a[2]) != Ram16(kHome + 0x3C)) {
            return false;
        }
        c.a[3] = 0xFF000000 | kHome;
        c.pc = 0x05E738;
        return true;
    }
    // 0570EC: sixteen things thrown at once (034F78, by number, +0C), the 3rd at the first player, the 6th at the second, the 9th
    // at the third, from 224 beside him: the 12th, which falls anywhere, at the fourth
    bool FallsOnFourth(M68K &c) {
        const uint32_t thing = c.a[0];
        if (!Playing4() || Ram8(thing + 0x0C) != 12) {
            return false;
        }
        const bool left = Ram8(thing + 0x1F) != 0;
        SetRam8(thing + 0x2E, 0x0A);
        SetRam32(thing + 0x44, 0xFFF80000);
        SetRam16(thing + 0x18, Ram16(kHome + 0x18));
        SetRam16(thing + kX, static_cast<uint16_t>(Ram16(kHome + kX) + (left ? 0xE0 : -0xE0)));
        SetRam32(thing + 0x40, left ? 0xFFF80000 : 0x00080000);
        Return(c);
        return true;
    }
    // 0576E8: twelve things that go after a player, by number one for each of the three in turn (057710; +A0 him, +A7 and +1C his
    // place): of four, every fourth one's
    bool GoesAfterFourth(M68K &c) {
        const uint32_t thing = c.a[0];
        if (Playing4() && (Ram8(thing + 0x0C) & 3) == 3) {
            SetRam16(thing + 0xA0, static_cast<uint16_t>(kHome));
            SetRam8(thing + 0xA7, 2);
            SetRam8(thing + 0x1C, 2);
        }
        return false;
    }
} // namespace

namespace knights::four {
void RegisterTargets() {
    AddHook(0x0570EC, "FallsOnFourth", FallsOnFourth);
    AddHook(0x0576E8, "GoesAfterFourth", GoesAfterFourth);
    AddHook(0x00349A, "ChoosesTurn", Chooses);
    AddHook(0x003550, "ChoosesNearest", Chooses);
    AddHook(0x0036C2, "ChoosesFirst", Chooses);
    AddHook(0x003778, "ChoosesAny", Chooses);
    AddHook(0x003DDC, "ChoosesAgain", Chooses);
    AddHook(0x003F94, "ChoosesAhead", Chooses);
    AddHook(0x00479E, "ChoosesNear", Chooses);
    AddHook(0x0048F0, "AnyThere", Chooses);
    AddHook(0x004916, "ChoosesSide", Chooses);
    AddHook(0x02E6BC, "ChoosesNear2", Chooses);
    AddHook(0x04C638, "ChoosesNear3", Chooses);
    AddHook(0x02F394, "PastHim1", PastHim);
    AddHook(0x03A5AE, "PastHim2", PastHim);
    AddHook(0x03BFD6, "LeapsAt", LeapsAt);
    AddHook(0x03C068, "MostPoints", MostPoints);
    AddHook(0x03C0AE, "MostPointsThird", MostPointsThird);
    AddHook(0x04786E, "Blades", Blades);
    AddHook(0x05417E, "Struck1", Struck);
    AddHook(0x05A8C6, "Struck2", Struck);
    AddHook(0x05A068, "Faces", Faces);
    AddHook(0x05A57E, "AnyDown", AnyDown);
    AddHook(0x05E71A, "WithHim", WithHim);
    AddHook(0x004148, "TurnsOn", TurnsOn);
}
} // namespace knights::four

} // namespace cps2recomp
