// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the tally at a round's end in four columns.
//
// The tally (a task from 01691A on) gives each player in the game a column: its record's +D6 the column's place on the
// text screen (016BAA: from 016BDE's by the players in, 0 for one not in), each line drawn at a place plus it (its
// "1P" 016EF4, its words by 000A08 and its numbers by 01734A), its bonuses at +D8 (vitality), +DA (victory), +DC
// (special) and its total at +DE, the round's bonus and time added to each total (017088, 0170B2). Each is a loop of
// the three records (moveq #2,d7, from A5+3E1C on). With four the columns are the four panels' (12 columns), the
// loops go on to the fourth's record, it is given the bonus and time too (the least health and the most special of
// the four: four_checks.cpp), and its words are fitted to 12 columns (000A08's lines being 16 wide).
#include "four.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    constexpr uint16_t kColumn = 0x600, kRowsDown = 0x34; // (a panel's 12 columns; the rows as the game's)

    // The columns (016BAA: +D6 of each of the three from 016BDE's): the four panels'
    bool ColumnsFour(M68K &c) { // 016BAA
        if (!g_four) {
            return false;
        }
        const uint8_t in = Ram8(kMaskIn);
        for (int p = 0; p < 4; p++) {
            SetRam16(Record(p) + 0xD6, (in >> p) & 1 ? static_cast<uint16_t>(kColumn * p + kRowsDown) : 0);
        }
        c.pc = 0x016CA4;
        c.cycles += 80;
        return true;
    }
    // A loop of the three records (lea 0xE0(a0),a0 then dbra d7, at the third's with D7 at its last): once more for
    // the fourth's
    bool LoopFour(M68K &c) {
        if (g_four && (c.d[7] & 0xFFFF) == 0 && (c.a[0] & 0xFFFFFF) == kPastThird - 0xE0) {
            c.a[0] = InRegister(kFourth - 0xE0);
            SetLow16(c.d[7], 1);
        }
        return false;
    }
    // The bonus and time given to each total (017088, 0170B2: the three's +DE, D1 each time): the fourth's too
    bool GivenFour(M68K &c) { // 017088, 0170B2
        if (g_four) {
            SetRam16(kFourth + 0xDE, static_cast<uint16_t>(Ram16(kFourth + 0xDE) + (c.d[1] & 0xFFFF)));
        }
        return false;
    }
    // The panels of those not in cleared at the last round (016C08: 16 columns each)
    bool ClearedFour(M68K &c) { // 016C08
        if (!g_four) {
            return false;
        }
        const uint8_t in = Ram8(kMaskIn);
        for (int p = 0; p < 4; p++) {
            if (!((in >> p) & 1)) {
                Blanked(c, TextAt(kPanelColumns * p, 0), kPanelColumns, 4);
            }
        }
        Return(c);
        c.cycles += 384;
        return true;
    }
    // A column's words (000A08: A1 its colour then its letters to a negative, A2 its place, a column on each 0x80),
    // 16 wide: the letters fitted to 12, BONUS at the right, the others at the left
    bool WordsFour(M68K &c) { // 000A08
        const uint32_t from = Ram32(c.a[7]) & 0xFFFFFF;
        if (!g_four || from < 0x016E00 || from >= 0x017350) {
            return false;
        }
        uint32_t at = c.a[1];
        const uint16_t colour = static_cast<uint16_t>(c.Read(at++, 0));
        char letters[48];
        int n = 0;
        for (;;) {
            const uint8_t ch = static_cast<uint8_t>(c.Read(at++, 0));
            if (ch & 0x80) {
                break;
            }
            if (n < 47) {
                letters[n++] = static_cast<char>(ch);
            }
        }
        int first = 0, last = n;
        while (first < last && letters[first] == ' ') {
            first++;
        }
        while (last > first && letters[last - 1] == ' ') {
            last--;
        }
        const int width = std::min(last - first, 12);
        const bool right = width == 5 && std::equal(letters + first, letters + first + 5, "BONUS");
        const int start = right ? 12 - width : 0;
        for (int column = 0; column < 12; column++) {
            const int i = column - start;
            const uint8_t ch = i >= 0 && i < width ? static_cast<uint8_t>(letters[first + i]) : ' ';
            c.Write(c.a[2] + static_cast<uint32_t>(column) * kTextColumn, 1, 0xD000u | ch);
            c.Write(c.a[2] + static_cast<uint32_t>(column) * kTextColumn + 2, 1, colour);
        }
        c.a[1] = at;
        c.a[2] += kPanelColumns * kTextColumn;
        SetLow16(c.d[1], colour);
        c.pc = from;
        c.a[7] += 4;
        c.cycles += 40 + 30 * 12;
        return true;
    }
    // A column's "1P" (016EF4: its digit at its place's column 6, the P at 8, by 0173B0): at columns 4 and 6
    bool NumberAtFour(M68K &c) { // 0173B0
        if (g_four && (Ram32(c.a[7]) & 0xFFFFFF) == 0x016F0A) {
            c.a[4] -= 0x100;
        }
        return false;
    }
    // A column's numbers (01734A: six big digits, 12 columns, at its place's column 1 for a bonus, 2 for its total):
    // at its first column
    bool NumbersAtFour(M68K &c) { // 01734A
        if (!g_four) {
            return false;
        }
        switch (Ram32(c.a[7]) & 0xFFFFFF) {
        case 0x016F86: // (its vitality, 016F82)
        case 0x01715E: // (its vitality, 01715A)
        case 0x0172EE: // (its victory or special, 0172EA)
        case 0x017340: // (its special, 01733C)
            c.a[4] -= 0x80;
            break;
        case 0x01714C: // (its total, 017148)
        case 0x0171F2: // (its total, 0171EE)
            c.a[4] -= 0x100;
            break;
        default:
            break;
        }
        return false;
    }
} // namespace

void RegisterFourTally() {
    AddHook(HookAt(0x016BAA), "ColumnsFour", ColumnsFour);
    AddHook(HookAt(0x016DAC), "LoopFour", LoopFour);
    AddHook(HookAt(0x016F18), "LoopFour", LoopFour);
    AddHook(HookAt(0x016F86), "LoopFour", LoopFour);
    AddHook(HookAt(0x017102), "LoopFour", LoopFour);
    AddHook(HookAt(0x01715E), "LoopFour", LoopFour);
    AddHook(HookAt(0x0171F2), "LoopFour", LoopFour);
    AddHook(HookAt(0x0172EE), "LoopFour", LoopFour);
    AddHook(HookAt(0x017340), "LoopFour", LoopFour);
    AddHook(HookAt(0x017088), "GivenFour", GivenFour);
    AddHook(HookAt(0x0170B2), "GivenFour", GivenFour);
    AddHook(HookAt(0x016C08), "ClearedFour", ClearedFour);
    AddHook(HookAt(0x000A08), "WordsFour", WordsFour);
    AddHook(HookAt(0x0173B0), "NumberAtFour", NumberAtFour);
    AddHook(HookAt(0x01734A), "NumbersAtFour", NumbersAtFour);
}

} // namespace cps2recomp
