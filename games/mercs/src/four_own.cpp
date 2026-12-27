// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player (four.cpp): the places where the game takes a player's own by its +4D, the player's number
// (0-2), as "the first's if 0, the second's if 1, else the third's" or from a table of three. With the fourth's 3, the
// third's would be taken, or a table read past its end; here the fourth's own are:
//
// - its gun (kCompanion4: the three's at FF49A8, FF4A28, FF4AA8; 029E10 makes them),
// - its bits as a shooter (C0; the three's 00, 40, 80: points go to the score they name, 0029C4),
// - where its Mega Crashes left are written (023B3E) and the bits of the Mega Crash's points (A5+6044),
// - its animations' tables (029242: the first's, as its Merc is the first's).
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    bool Is4(uint32_t a) {
        return g_four && IsFourth(a);
    }

    // 004770: a player's gun let go of (from the table at 004780 by +4D: 00478C, 00479C, 0047AC), A1 + 6 its +7C
    bool GunGoneFour(M68K &c) {
        if (!Is4(c.a[0])) {
            return false;
        }
        SetRam8(kCompanion4, 0);
        c.a[1] += 6;
        SetRam32(kFourth + 0x7C, c.a[1]);
        c.pc = Ram32(c.a[7]); // (rts)
        c.a[7] += 4;
        return true;
    }
    // 005FA8, 0060B6, 0062B2, 006390: a player's gun (A2, by A1's +4D) to be made again (its +28 FF)
    bool GunAgainFour(M68K &c) {
        if (Is4(c.a[1])) {
            c.a[2] = kCompanion4;
        }
        return false;
    }
    // 025326, 02757E, 028690, 0287B6 (the player A2), 029326 (A0): a player's gun's +28 (A3) to be 5
    bool GunAtA2(M68K &c) {
        if (Is4(c.a[2])) {
            c.a[3] = kCompanion4 + 0x28;
        }
        return false;
    }
    bool GunAtA0(M68K &c) {
        if (Is4(c.a[0])) {
            c.a[3] = kCompanion4 + 0x28;
        }
        return false;
    }
    // 024D54, 0271EE, 028486: D7 the shooter's bits of the player A4
    bool ShooterFour(M68K &c) {
        if (Is4(c.a[4])) {
            SetLow8(c.d[7], 0xC0);
        }
        return false;
    }
    // 023B76: a Mega Crash set off by the player A0: its count written at A6, its points' bits at A5+6044
    bool MegaCrashFour(M68K &c) {
        if (Is4(c.a[0])) {
            c.a[6] = kMegaCrashAt4;
            SetRam8(kVars + 0x6044, 0xC0); // (A5+6044: FFE044)
        }
        return false;
    }
    // 02925E: A2 the player A0's table (029380, 0294C0, 029600)
    bool TableFour(M68K &c) {
        if (Is4(c.a[0])) {
            c.a[2] = 0x029380;
        }
        return false;
    }
} // namespace

namespace mercs::four {
void RegisterOwn() {
    AddHook(0x004770, "GunGoneFour", GunGoneFour);
    AddHook(0x005FA8, "GunAgainFour1", GunAgainFour);
    AddHook(0x0060B6, "GunAgainFour2", GunAgainFour);
    AddHook(0x0062B2, "GunAgainFour3", GunAgainFour);
    AddHook(0x006390, "GunAgainFour4", GunAgainFour);
    AddHook(0x025326, "GunAtA2_1", GunAtA2);
    AddHook(0x02757E, "GunAtA2_2", GunAtA2);
    AddHook(0x028690, "GunAtA2_3", GunAtA2);
    AddHook(0x0287B6, "GunAtA2_4", GunAtA2);
    AddHook(0x029326, "GunAtA0", GunAtA0);
    AddHook(0x024D54, "ShooterFour1", ShooterFour);
    AddHook(0x0271EE, "ShooterFour2", ShooterFour);
    AddHook(0x028486, "ShooterFour3", ShooterFour);
    AddHook(0x023B76, "MegaCrashCountFour", MegaCrashFour);
    AddHook(0x02925E, "TableFour", TableFour);
}
} // namespace mercs::four

} // namespace cps2recomp
