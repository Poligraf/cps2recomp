// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the ending's tally of the bosses each has beaten.
//
// After the last fight (00CCBA) each player's bosses are tallied (00D934): its character's name (00DA7E, from the
// table of names 00DC6C), then a boss of each one's list every 20 frames (00DC94: its name, how many times its worth,
// and that added to its total), each player a column whose place (A5-7F5C by the place times 4) goes down two rows a
// boss; then TOTAL and the totals (00DA16, 00DA32), and the totals counted into their scores (00DB36: a thousand or
// the hundreds at a time, each redrawn, a column of 16 cleared first). Where the columns are, and how a boss's line is
// laid out, go by those taking part: one, two (two columns of 24) or three (three of 16, each line 15 wide).
//
// With the fourth taking part it is two halves of two, the game's lines for two: the first and second at the top, the
// third and fourth below, each name above its column; TOTAL and the totals four along the bottom, 12 columns each,
// the totals' clearing 12 columns. The fourth's own (its list, column and total: four.h) are put in the third's
// places while the game's code does a boss of the fourth's, and taken back after; its total counted down here.
#include "four.h"

#include <algorithm>
#include <utility>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    constexpr uint32_t kAt = kVars - 0x784, kCount = kVars - 0x790, kColumn = kVars - 0x7F5C, kTotal = kVars - 0x7F50;
    constexpr uint32_t kNames = 0x00DC6C; // (8 bytes a character)

    bool TallyFour() {
        return g_four && (Ram8(kMaskPart) & 8) != 0;
    }
    // The places by the place: a column of bosses, its name, its total (its first byte's place: none of the game's
    // totals reach a million, so the three bytes after it fill the 12 columns)
    constexpr int kListColumn[4] = {2, 26, 2, 26}, kListRow[4] = {4, 4, 15, 15};
    constexpr int kNameColumn[4] = {8, 32, 8, 32}, kNameRow[4] = {3, 3, 14, 14};
    constexpr int kTotalsRow = 26, kWordsRow = 24;
    uint32_t TotalAt(int place) {
        return TextAt(kPanelColumns * place - 4, kTotalsRow);
    }

    // The fourth's in the third's places, or back
    void Swapped() {
        const auto swap32 = [](uint32_t a, uint32_t b) {
            const uint32_t t = Ram32(a);
            SetRam32(a, Ram32(b));
            SetRam32(b, t);
        };
        swap32(kAt + 8, kBossAt4);
        swap32(kColumn + 8, kBossColumn4);
        swap32(kTotal + 8, kBossTotal4);
        const uint16_t count = Ram16(kCount + 8);
        SetRam16(kCount + 8, Ram16(kBossCount4));
        SetRam16(kBossCount4, count);
    }

    // --- The tally begun (00D934): the columns and the totals made, the names drawn, the fourth's list put first to
    // last (as 00D9C0 does the three's, which it goes on to)
    bool TallyBegunFour(M68K &c) { // 00D934
        if (!TallyFour()) {
            return false;
        }
        const uint8_t part = Ram8(kMaskPart);
        for (int p = 0; p < 4; p++) {
            const uint32_t column = TextAt(kListColumn[p], kListRow[p]);
            SetRam32(p < 3 ? kColumn + 4 * static_cast<uint32_t>(p) : kBossColumn4, column);
            SetRam32(p < 3 ? kTotal + 4 * static_cast<uint32_t>(p) : kBossTotal4, 0);
            if (part & (1 << p)) {
                CallKeeping(c, 0x00DA7E, [&] {
                    c.a[1] = kNames + 8 * static_cast<uint32_t>(Ram16(Record(p) + 0x20));
                    c.a[2] = TextAt(kNameColumn[p], kNameRow[p]);
                });
            }
        }
        const uint32_t at = Ram32(kBossAt4), n = std::min<uint32_t>(Ram16(kBossCount4), 16);
        for (uint32_t i = 0; i < n / 2; i++) {
            const uint32_t a = at + 4 * i, b = at + 4 * (n - 1 - i), t = Ram32(a);
            SetRam32(a, Ram32(b));
            SetRam32(b, t);
        }
        c.d[7] = 0;
        c.a[1] = InRegister(kAt);
        c.a[2] = InRegister(kCount);
        c.pc = 0x00D9C0;
        c.cycles += 2000;
        return true;
    }
    // Every 20 frames a boss of each (00DC94): the fourth's after, with the game's code in the third's places; and the
    // wait goes on while any has one left (00DA00)
    bool TallyStepFour(M68K &c) { // 00DA00
        if (!TallyFour()) {
            return false;
        }
        if (Ram16(kBossCount4) != 0) {
            Swapped();
            CallKeeping(c, 0x00DC96, [&] { c.d[7] = 8; });
            Swapped();
        }
        if ((Ram16(kCount) | Ram16(kCount + 4) | Ram16(kCount + 8) | Ram16(kBossCount4)) != 0) {
            c.pc = 0x00D9F4;
            c.cycles += 40;
            return true;
        }
        return false;
    }
    // A boss's line laid out by those taking part (00DD18: D0 their bits, a jump by them): with the fourth, for two
    bool LineFour(M68K &c) { // 00DD18
        if (!g_four) {
            return false;
        }
        c.d[0] = TallyFour() ? 3 : c.d[0] & ~8u;
        return false;
    }

    // TOTAL under each taking part (00DA16: the game's line by their bits, 3 at most)
    bool TotalWordsFour(M68K &c) { // 00DA16
        if (!TallyFour()) {
            return false;
        }
        const uint8_t part = Ram8(kMaskPart);
        for (int p = 0; p < 4; p++) {
            if (part & (1 << p)) {
                BigWord(c, kPanelColumns * p + 1, kWordsRow, "TOTAL", 1);
            }
        }
        c.pc = 0x00DA32;
        c.cycles += 400;
        return true;
    }

    // A total drawn (A1 its first byte's place, A4 its bytes; 0180EA a byte's digits without a leading 0, 0180A0 with):
    // as 00DA6A does the three's first, and 00DBA4 each as it is counted down (`kAll`: its last byte too when all are
    // 0, one byte's place back)
    void DrawTotal(M68K &c, uint32_t at, uint32_t bytes, bool kAll) {
        const Kept kept(c);
        c.a[1] = at;
        c.d[4] = 0x1F;
        const int looked = kAll ? 4 : 3;
        int i = 0;
        for (; i < looked && Ram8(bytes + static_cast<uint32_t>(i)) == 0; i++) {
            c.a[1] += 0x200;
        }
        if (i == looked) {
            if (kAll) {
                c.a[1] -= 0x200;
            }
            SetLow16(c.d[1], 0); // (move.w #0,d1, as 00DBA4)
            Bsr(c, 0x0180EA);
        } else {
            SetLow16(c.d[1], Ram8(bytes + static_cast<uint32_t>(i)));
            Bsr(c, 0x0180EA);
            for (int j = i + 1; j < 4; j++) {
                SetLow16(c.d[1], Ram8(bytes + static_cast<uint32_t>(j)));
                Bsr(c, 0x0180A0);
            }
        }
        kept.Put(c);
    }
    // Each total's place (00DA5A: by those taking part, from its column's): four along the bottom with the fourth
    bool TotalPlaceFour(M68K &c) { // 00DA5A (add.w d4,d4: D4 their bits, D7 the place times 4)
        if (!g_four) {
            return false;
        }
        if (!TallyFour()) {
            c.d[4] &= ~8u;
            return false;
        }
        const uint32_t at = TotalAt(static_cast<int>((c.d[7] & 0xFFFF) / 4));
        c.d[0] = at;
        SetRam32(kColumn + (c.d[7] & 0xFFFF), at);
        c.a[1] = at;
        c.d[4] = 0x1F;
        c.d[6] = 2;
        c.pc = 0x00DA6A;
        c.cycles += 60;
        return true;
    }
    // ... and after the three's, the fourth's, and its panel drawn again as theirs are (00DACC: 002FBC)
    bool FourthTotalFour(M68K &c) { // 00DACC
        if (!TallyFour()) {
            return false;
        }
        SetRam32(kBossColumn4, TotalAt(3));
        DrawTotal(c, TotalAt(3), kBossTotal4, false);
        CallKeeping(c, 0x002FBC, [&] { c.a[0] = InRegister(kFourth); });
        return false;
    }

    // --- The totals counted into the scores (00DB36: each pass the third's to the first's, A5-7F42 kept set while any
    // is left; each a thousand at a time, or its hundreds first, BCD, and its score given as much: 0012AE's 0x18,
    // 00DB0C's word by the hundreds or 0x15 for a thousand, the place times 4): the fourth's first in each pass
    void Subtracted(uint32_t total, const uint8_t (&amount)[4]) { // (sbcd, the last byte first)
        int borrow = 0;
        for (int i = 3; i >= 0; i--) {
            const uint8_t t = Ram8(total + static_cast<uint32_t>(i));
            int lo = (t & 0xF) - (amount[i] & 0xF) - borrow;
            int hi = (t >> 4) - (amount[i] >> 4);
            if (lo < 0) {
                lo += 10;
                hi--;
            }
            borrow = hi < 0 ? 1 : 0;
            if (hi < 0) {
                hi += 10;
            }
            SetRam8(total + static_cast<uint32_t>(i), static_cast<uint8_t>((hi << 4) | lo));
        }
    }
    bool CountedFour(M68K &c) { // 00DB46 (the pass's first: D7 2)
        if (!TallyFour() || (c.d[7] & 0xFFFF) != 2 || Ram32(kBossTotal4) == 0) {
            return false;
        }
        uint8_t amount[4] = {0, 0, 0x10, 0};
        uint16_t given = 0x1500;
        const uint8_t hundreds = Ram8(kBossTotal4 + 2) & 0xF;
        if (hundreds != 0) {
            amount[2] = hundreds;
            given = static_cast<uint16_t>(c.Read(0x00DB0C + 2 * hundreds, 1));
        }
        SetRam8(kVars - 0x7F42, amount[2]); // (the pass goes on)
        Subtracted(kBossTotal4, amount);
        const uint32_t at = Ram32(kBossColumn4);
        Blanked(c, at + 4 * kTextColumn, kPanelColumns, 2); // (from its first digit's place)
        DrawTotal(c, at, kBossTotal4, true);
        CallKeeping(c, 0x0012AE, [&] {
            c.d[0] = 0x18;
            c.d[1] = static_cast<uint32_t>((given & 0xFF00) | 0x0C);
        });
        return false;
    }
    // The three's each cleared from its first digit's place, 12 columns (00DB8E: 16 from its total's place, A3, D3)
    bool ClearedFour(M68K &c) { // 00DB8E
        if (TallyFour() && (c.d[3] & 0xFFFF) == 0xF) {
            c.a[3] += 0x200;
            SetLow16(c.d[3], 0xB);
        }
        return false;
    }
} // namespace

void RegisterFourBosses() {
    AddHook(HookAt(0x00D934), "TallyBegunFour", TallyBegunFour);
    AddHook(HookAt(0x00DA00), "TallyStepFour", TallyStepFour);
    AddHook(HookAt(0x00DD18), "LineFour", LineFour);
    AddHook(HookAt(0x00DA16), "TotalWordsFour", TotalWordsFour);
    AddHook(HookAt(0x00DA5A), "TotalPlaceFour", TotalPlaceFour);
    AddHook(HookAt(0x00DACC), "FourthTotalFour", FourthTotalFour);
    AddHook(HookAt(0x00DB46), "CountedFour", CountedFour);
    AddHook(HookAt(0x00DB8E), "ClearedFour", ClearedFour);
}

} // namespace cps2recomp
