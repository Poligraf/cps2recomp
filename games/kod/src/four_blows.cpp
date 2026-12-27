// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons' fourth player (four.cpp): its blows. Each player's swings, arrows and spells are objects of its
// own: ten of 0x80 for each of the three (FF16DA, FF1BDA, FF20DA), handed out from a list of its own (made at 0016AE:
// the count at A5+F5A/F5C/F5E, the list's top at A5+F76/F7A/F7E) by 0019EE/001A08/001A22 and given back by
// 0018B8/0018CC/0018E0. The code that makes a blow picks the routine from a table of three by the player's number
// (+02, a jsr), the code that ends one from a table of three by the blow's player (+36, a jmp, the routine's last).
// The game runs the thirty each frame (00D5F6) and an enemy looks for a blow among them (0069B6).
//
// The fourth gets ten of its own in spare RAM, with a list as the three's; at each table's call for the fourth (its
// number 3, so the table's fourth long, which is the code after it) the hook does the list's work, and the fourth's
// ten are run, and looked at by the enemies, after the thirty.
#include "four.h"

#include <iterator>

namespace cps2recomp {

namespace {
    using namespace kod;
    using namespace kod::four;

    constexpr uint32_t kBlows4 = kSpare + 0x400;     // its ten blows (0x80 each, to FFF8FF)
    constexpr int kBlowCount = 10;
    constexpr uint32_t kList4 = kSpare + 0x900;      // the list (ten longs; the top's end FFF928)
    constexpr uint32_t kListEnd4 = kList4 + 4 * kBlowCount;
    constexpr uint32_t kListTop4 = kSpare + 0x928;   // long: the list's top
    constexpr uint32_t kFree4 = kSpare + 0x92C;      // word: how many are in the list
    constexpr uint32_t kRunTable = 0x00D61C;         // the blows' routines by +02 (00D5F6's)

    // A table's call: the instruction, and the register with the place times 4
    struct TableCall {
        uint32_t address;
        uint8_t reg;
    };
    // jsr (a4) to the routine that hands out one: A1 the blow, carry set when none is left
    constexpr TableCall kTakes[] = {
        {HookAt(0x011BF4), 0}, {HookAt(0x012154), 0}, {HookAt(0x0121FC), 0}, {HookAt(0x0125EA), 0},
        {HookAt(0x012A1C), 0}, {HookAt(0x013656), 0}, {HookAt(0x013A7A), 0}, {HookAt(0x013D62), 4},
        {HookAt(0x014652), 4},
    };
    // jmp (a4) to the routine that gives A0 back (the end of the routine that jumps)
    constexpr TableCall kGives[] = {
        {HookAt(0x011FC2), 0}, {HookAt(0x0121EE), 0}, {HookAt(0x012470), 0}, {HookAt(0x012C1A), 0},
        {HookAt(0x013916), 0},
    };

    uint8_t PlaceAt(M68K &c, const TableCall *calls, size_t count) {
        for (size_t n = 0; n < count; n++) {
            if (calls[n].address == c.pc) {
                return static_cast<uint8_t>((c.d[calls[n].reg] & 0xFFFF) >> 2);
            }
        }
        return 0;
    }

    bool MakeList4(M68K &c) { // 00171A: the three's lists made (the rts of 0016AE)
        const uint32_t a0 = c.a[0];
        const uint32_t d0 = c.d[0], d1 = c.d[1];
        const uint32_t a4 = c.a[4];
        uint32_t top = kListEnd4;
        for (int n = 0; n < kBlowCount; n++) {
            c.a[0] = kBlows4 + static_cast<uint32_t>(n) * 0x80;
            Bsr(c, 0x001C7C); // (clears the 0x80)
            top -= 4;
            SetRam32(top, c.a[0]);
        }
        SetRam32(kListTop4, top);
        SetRam16(kFree4, kBlowCount);
        c.a[0] = a0;
        c.d[0] = d0;
        c.d[1] = d1;
        c.a[4] = a4;
        return false;
    }

    bool TakeFour(M68K &c) { // as 0019EE
        if (PlaceAt(c, kTakes, std::size(kTakes)) != 3) {
            return false;
        }
        const uint16_t free = Ram16(kFree4);
        if (free == 0) {
            c.flagX = c.flagN = c.flagZ = c.flagV = false;
            c.flagC = true;
        } else {
            const uint32_t top = Ram32(kListTop4);
            c.a[1] = Ram32(top);
            c.a[4] = top + 4;
            SetRam32(kListTop4, top + 4);
            SetRam16(kFree4, static_cast<uint16_t>(free - 1));
            const uint8_t d0 = c.d[0] & 0xFF; // or.b d0,d0
            c.flagN = (d0 & 0x80) != 0;
            c.flagZ = d0 == 0;
            c.flagV = c.flagC = false;
        }
        c.pc += 2;
        return true;
    }

    bool GiveFour(M68K &c) { // as 0018B8
        if (PlaceAt(c, kGives, std::size(kGives)) != 3) {
            return false;
        }
        Bsr(c, 0x001C38); // (clears the blow)
        const uint32_t top = Ram32(kListTop4) - 4;
        SetRam32(top, c.a[0]);
        SetRam32(kListTop4, top);
        SetRam16(kFree4, static_cast<uint16_t>(Ram16(kFree4) + 1));
        c.a[4] = top;
        Return(c);
        return true;
    }

    bool RunFour(M68K &c) { // 00D61A: the thirty run (the rts of 00D5F6)
        if (!g_four) {
            return false;
        }
        const uint32_t a0 = c.a[0];
        const uint32_t d7 = c.d[7];
        for (int n = 0; n < kBlowCount; n++) {
            const uint32_t blow = kBlows4 + static_cast<uint32_t>(n) * 0x80;
            if (Ram8(blow) == 0) {
                continue;
            }
            c.a[0] = blow;
            c.d[0] = Ram16(blow + 2);
            c.a[1] = c.Read(kRunTable + c.d[0], 2);
            Bsr(c, c.a[1]);
        }
        c.a[0] = a0;
        c.d[7] = d7;
        return false;
    }

    bool HitFour(M68K &c) { // 0069D6: an enemy (A0, its box A1) found no blow among the thirty
        if (!g_four || (Ram8(c.a[0] + 0x2B) & 2) == 0) {
            return false;
        }
        const uint32_t a2 = c.a[2];
        for (int n = 0; n < kBlowCount; n++) {
            const uint32_t blow = kBlows4 + static_cast<uint32_t>(n) * 0x80;
            if (Ram8(blow) == 0) {
                continue;
            }
            c.a[2] = blow;
            Bsr(c, 0x006A10);
            if (!c.flagZ) {
                c.pc = 0x006A0A;
                return true;
            }
        }
        c.a[2] = a2;
        return false;
    }
} // namespace

namespace kod::four {
void RegisterBlows() {
    AddHook(0x00171A, "MakeList4", MakeList4);
    for (const TableCall &call : kTakes) {
        AddHook(call.address, "TakeFour", TakeFour);
    }
    for (const TableCall &call : kGives) {
        AddHook(call.address, "GiveFour", GiveFour);
    }
    AddHook(0x00D61A, "RunFour", RunFour);
    AddHook(0x0069D6, "HitFour", HitFour);
}
} // namespace kod::four

} // namespace cps2recomp
