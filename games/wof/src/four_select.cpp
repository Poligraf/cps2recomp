// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): its cursor and its choosing at the opening's character select.
//
// The select (017D12 on, A6 its task's record) has the five characters' figures as objects from A5+40BC (0xE0 each,
// by the character) and the three players' cursors after them (FFC51C the third's, FFC5FC the second's, FFC6DC the
// first's), each linked to its player's record (+3A, both ways). Its record has who started (+1D, a bit by place), the
// characters taken (+18, a bit each: at first each player's is its place's, so the started mask), who has chosen (+1E)
// and how many have (+1F), and how many must (+1A). Each frame (0180FA) each started player's figure is run, its
// character marked taken in D7, then each place's controls looked at (018142: A1 its controls, A2 its record's
// character, D2 the place), a player who starts during the select given a cursor and a character (0183A8), and when
// all have chosen (+1F = +1A) the screen ends (018262).
//
// The fourth's: character 3 at first (Kadan's: the others' are the place's), its cursor the object after the three's
// (A5+47BC, which nothing on the screen has), its turn first in the controls' loop, and it is run as the third's is
// wherever the game names the third's. Its cursor is the first's in palette 92 (the players' are 90, 91, 93), its "1"
// made a "4" in the object list the board takes: four_label.cpp.
#include "four.h"

#include <bit>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    constexpr uint32_t kCursor4 = kVars + 0x47BC;
    constexpr uint32_t kChar4 = kFourth + 0x20;      // (the fourth record's character)
    constexpr uint32_t kTaken = 0x18, kStarted = 0x1D; // (the select's record)
    constexpr uint16_t kFirstChar4 = 3;
    constexpr uint16_t kCursorX4 = 0x100; // (character 3's: 018218)
    constexpr uint32_t kCursorLook = 0x000A569A; // (the first's: 01805A's table)

    bool Started4(M68K &c) {
        return g_four && (Ram8(c.a[6] + kStarted) & 8) != 0;
    }

    // 017E1C: the started mask (taken whole: four.cpp's ThreeBits is not on it) made the characters taken and the
    // players started, and how many must choose from it (017E28: a table of eight); the fourth's character its first
    bool SelInitFour(M68K &c) { // 017E28 (move.b $17DB6(pc,d0.w),0x1A(a6))
        if (!g_four) {
            return false;
        }
        SetRam8(c.a[6] + 0x1A, static_cast<uint8_t>(std::popcount(c.d[0] & 0x0F)));
        SetRam16(kChar4, kFirstChar4);
        c.pc = 0x017E2E;
        c.cycles += 18;
        return true;
    }

    // 017EE2 makes the three cursors (shown, +0 0x101, for those started); the fourth's after them. And its character's
    // portrait in its colours, as 017EBA has done for the three (grey until then; 018440: D6 the character, D4 the
    // palette)
    bool SelCursorFour(M68K &c) { // 017F24 (rts)
        if (!g_four) {
            return false;
        }
        SetRam16(kFourth + 0x3A, static_cast<uint16_t>(kCursor4));
        SetRam16(kCursor4 + 0x3A, static_cast<uint16_t>(kFourth));
        SetRam16(kCursor4, (Ram8(kMaskStarted) & 8) ? 0x101 : 0x100);
        SetRam16(kCursor4 + 0x02, 0x1C);
        SetRam16(kCursor4 + 0x0C, 0x34);
        SetRam16(kCursor4 + 0x04, kCursorX4);
        SetRam8(kCursor4 + 0x17, kPalette4);
        CallKeeping(c, 0x00252C, [&] {
            c.a[0] = InRegister(kCursor4);
            c.a[4] = kCursorLook;
        });
        if (Ram8(kMaskStarted) & 8) {
            CallKeeping(c, 0x018440, [&] { c.d[6] = c.d[4] = kFirstChar4; });
        }
        return false;
    }

    // 017D60: the figures drawn, then the three cursors run (2520) and drawn (15F8): the fourth's after them
    bool SelRunFour(M68K &c) { // 017DAA (after the cursors)
        if (!g_four || Ram16(kFourth + 0x3A) != static_cast<uint16_t>(kCursor4)) {
            return false;
        }
        CallKeeping(c, 0x002520, [&] { c.a[0] = InRegister(kCursor4); });
        CallKeeping(c, 0x0015F8, [&] { c.a[0] = InRegister(kCursor4); });
        return false;
    }

    // 0180FA: each started player's figure run and its character marked taken (D7, 018316)
    bool SelFigureFour(M68K &c) { // 01812C (bsr $183A8, after the three's)
        if (!Started4(c)) {
            return false;
        }
        const uint16_t ch = Ram16(kChar4);
        CallKeeping(c, 0x018316, [&] { c.d[0] = ch; });
        c.d[7] |= 1u << (ch & 31);
        return false;
    }

    // 0183A8: a player who has started since (+1D against A5-1C58) given a cursor and the first character free; one a
    // frame, by the lowest place (its cursor found by shifting the bits: a fourth's would be the third's). The fourth's
    // when it is the only one new; with others new it waits for a frame of its own.
    bool SelJoinFour(M68K &c) { // 0183B0 (move.b d0,0x1D(a6))
        if (!g_four) {
            return false;
        }
        const uint8_t before = static_cast<uint8_t>(c.d[1]), now = static_cast<uint8_t>(c.d[0]);
        const uint8_t fresh = now & ~before;
        if (fresh == 8) {
            SetRam8(c.a[6] + kStarted, now);
            c.a[1] = InRegister(kCursor4);
            c.d[0] = 3;
            c.pc = 0x0183D6;
            c.cycles += 40;
            return true;
        }
        SetLow8(c.d[0], static_cast<uint8_t>((now & 7) | (before & 8)));
        return false;
    }
    // ... its record's character (0183E4: A5+3E3C and the table of the three's records by the place)
    bool SelJoinRecordFour(M68K &c) { // 0183EA (adda.w $1839E(pc,d0.w),a1)
        if (!g_four || (c.d[0] & 0xFFFF) != 6) {
            return false;
        }
        c.a[1] = InRegister(kChar4);
        c.pc = 0x0183EE;
        c.cycles += 14;
        return true;
    }

    // 018142: the loop through the places' controls, from the third's (D2 2, A1 A5-1C78, A2 the third's character),
    // each 4 bytes and a record before the one after: the fourth's first, then the three's as the game has them
    bool SelLoopFour(M68K &c) { // 018140 (moveq #2,d2)
        if (!g_four) {
            return false;
        }
        c.d[2] = 3;
        c.a[1] = InRegister(kIn4);
        c.a[2] = InRegister(kChar4);
        c.pc = 0x018142;
        c.cycles += 4;
        return true;
    }
    bool SelLoopNextFour(M68K &c) { // 0181F6 (subq.w #4,a1): after the fourth's, the third's
        if (!g_four || (c.d[2] & 0xFFFF) != 3) {
            return false;
        }
        c.a[1] = InRegister(kVars - 0x1C78 + 4);
        c.a[2] = InRegister(kVars + 0x3FFC + kPlayerSize);
        return false;
    }

    // 018366: a player's figure shown as chosen (D2 the place, its record's character by the table of the three's)
    bool SelChosenFour(M68K &c) { // 018372 (adda.w 0x0(a3,d4.w),a1)
        if (!g_four || (c.d[2] & 0xFFFF) != 3) {
            return false;
        }
        c.a[1] = InRegister(kChar4);
        c.pc = 0x018376;
        c.cycles += 14;
        return true;
    }

    // 017D48: the time up, each started player's chosen as its cursor is (018366)
    bool SelTimeUpFour(M68K &c) { // 017D5C (bra $18262)
        if (Started4(c)) {
            CallKeeping(c, 0x018366, [&] { c.d[2] = 3; });
        }
        return false;
    }

    // 01828C: the screen's last frames, each started player's figure run (018338)
    bool SelOutroFour(M68K &c) { // 0182C4 (after the three's)
        if (Started4(c)) {
            const uint16_t ch = Ram16(kChar4);
            CallKeeping(c, 0x018338, [&] { c.d[0] = ch; });
        }
        return false;
    }
} // namespace

void RegisterFourSelect() {
    AddHook(HookAt(0x017E28), "SelInitFour", SelInitFour);
    AddHook(HookAt(0x017F24), "SelCursorFour", SelCursorFour);
    AddHook(HookAt(0x017DAA), "SelRunFour", SelRunFour);
    AddHook(HookAt(0x01812C), "SelFigureFour", SelFigureFour);
    AddHook(HookAt(0x0183B0), "SelJoinFour", SelJoinFour);
    AddHook(HookAt(0x0183EA), "SelJoinRecordFour", SelJoinRecordFour);
    AddHook(HookAt(0x018140), "SelLoopFour", SelLoopFour);
    AddHook(HookAt(0x0181F6), "SelLoopNextFour", SelLoopNextFour);
    AddHook(HookAt(0x018372), "SelChosenFour", SelChosenFour);
    AddHook(HookAt(0x017D5C), "SelTimeUpFour", SelTimeUpFour);
    AddHook(HookAt(0x0182C4), "SelOutroFour", SelOutroFour);
}

} // namespace cps2recomp
