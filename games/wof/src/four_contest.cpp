// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the eating contest with four seats.
//
// The bonus round between rounds 2 and 3 (05A934 on) seats a player at each place, the computer at one nobody plays
// (a character nobody has, at random: 05A97A), the seats being the players' records in states of their own (05ABBE),
// run each frame (05A8B6) and each set where its place says (05AC60: x 40, C0, 140) with eleven objects of its food
// about it (05AC7C). A player eats by pressing button 1 (05AD84: its controls by its place). With four the seats are
// four, under the four panels (x 30, 90, F0, 150), the fourth's at the right.
//
// Who has finished a plate is judged (05B300: a count for each at the judge's +4, +8, +C, its place times 4 at +6,
// +A, +E; the record of the last at +24) and counted down at the end (05B464), the counts drawn at places by the
// place (05B3DA, 05B77C), each seat's results (05B5DE: a line at a place of its own, its food's icons at x by the
// place, 05B6B8) and words (05B55E: the number at +40 and the place). With four each is moved from its column of 16 to
// its column of 12, the fourth's after the third's (its count at the judge's +10, its results' objects at +4E); the
// results' lines are their icons and the score ("x1000=" left out: there is no room).
#include "four.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    constexpr uint16_t kSeatFirst = 0x30, kSeatApart = 0x60;

    // Each seat run each frame (05A8B6: the third's with three): the fourth's after them
    bool SeatsRunFour(M68K &c) { // 05A8DA
        if (g_four) {
            CallKeeping(c, 0x05ABBE, [&] { c.a[0] = InRegister(kFourth); });
        }
        return false;
    }
    // 05A97A seats each place: a player in the game (+0 0x101, its character taken, D6 a bit each) or the computer
    // (+0 clear, its character's place pushed); then (05A9E0, D7 2) each pushed one is given one not taken, at random
    bool SeatedFour(M68K &c) { // 05A9E0 (moveq #2,d7)
        if (!g_four) {
            return false;
        }
        uint16_t pushed = 0;
        SetRam16(kFourth, 0);
        if (Ram8(kMaskIn) & 8) {
            SetRam16(kFourth, 0x101);
            c.d[6] |= 1u << (Ram16(kFourth + 0x20) & 31);
        } else {
            pushed = static_cast<uint16_t>(kFourth + 0x20);
        }
        c.a[7] -= 2;
        SetRam16(c.a[7], pushed);
        SetLow16(c.d[7], 3);
        c.pc = 0x05A9E2;
        c.cycles += 30;
        return true;
    }
    // The players in the contest started (05AAA8, 05AB62: 001D68 each)
    bool StartedFour(M68K &c) { // 05AACC (jsr $13272: after the three's)
        if (FourthIn()) {
            CallKeeping(c, 0x001D68, [&] { c.a[0] = InRegister(kFourth); });
        }
        return false;
    }
    bool StartedAgainFour(M68K &c) { // 05AB62
        if (g_four && Ram8(kFourth) != 0) {
            CallKeeping(c, 0x001D68, [&] { c.a[0] = InRegister(kFourth); });
        }
        return false;
    }
    // A seat's place (05AC60: x from 05AC42's three by the place)
    bool SeatFour(M68K &c) { // 05AC6E (move.w $5AC42(pc,d1.w),d1)
        if (!g_four) {
            return false;
        }
        SetLow16(c.d[1], static_cast<uint16_t>(kSeatFirst + kSeatApart * (Ram16(c.a[0] + 0x7C) / 4)));
        c.pc = 0x05AC72;
        c.cycles += 14;
        return true;
    }
    // A player's controls (05AD8A: A5-1C80 by the place times 4, this frame's and the last's)
    bool EatControlsFour(M68K &c) { // 05AD92 (adda.w d0,a1)
        if (!g_four || (c.d[0] & 0xFFFF) != 0x0C) {
            return false;
        }
        c.a[1] = InRegister(kIn4);
        c.pc = 0x05AD94;
        c.cycles += 8;
        return true;
    }

    // A place on the text screen in the column of 16 of the place `from` moved to the column of 12 of `to`: 4 to the
    // left if past the fourth, else two thirds as far in
    uint32_t Moved(uint32_t at, int from, int to) {
        const int column = TextColumn(at);
        int within = column - 16 * from;
        within = within >= 4 ? within - 4 : within * 2 / 3;
        return at + static_cast<uint32_t>((kPanelColumns * to + within - column) * static_cast<int>(kTextColumn));
    }
    int Place(uint32_t timesFour) {
        return static_cast<int>((timesFour & 0xFFFF) / 4);
    }

    // The counts' places (05B3DA, 05B77C: by the place times 4)
    template <uint32_t kTable, int kReg> bool CountAtFour(M68K &c) { // movea.l $5B3DA or $5B77C(pc,d2.w),a1
        if (!g_four) {
            return false;
        }
        const int place = Place(c.d[kReg]), from = place < 3 ? place : 2;
        c.a[1] = Moved(static_cast<uint32_t>(c.Read(kTable + 4 * static_cast<uint32_t>(from), 2)), from, place);
        c.pc += 4;
        c.cycles += 18;
        return true;
    }
    // The icons' x (05B6B8: by the place times 2), three quarters as far into the seat
    bool IconsAtFour(M68K &c) { // 05B6E4 (move.w $5B6B8(pc,d2.w),d2)
        if (!g_four) {
            return false;
        }
        const int place = static_cast<int>((c.d[2] & 0xFFFF) / 2);
        SetLow16(c.d[2], static_cast<uint16_t>(kSeatFirst - 0x1E + kSeatApart * place));
        c.pc = 0x05B6E8;
        c.cycles += 14;
        return true;
    }

    // The judge: a winner (+2A's top bit) of the three's (05B30E on), else none (05B380): the fourth's
    bool WinnerFour(M68K &c) { // 05B380 (addq.b #4,0x29(a0))
        if (!g_four || Ram16(c.a[0] + 0x24) != 0 || !(Ram8(kFourth + 0x2A) & 0x80)) {
            return false;
        }
        SetLow8(c.d[1], static_cast<uint8_t>((Ram8(kThreePlayers) != 0 ? 0x1E : 0x23) + 2));
        c.a[4] = c.a[0] + 0x10;
        SetRam8(c.a[4], static_cast<uint8_t>(Ram8(c.a[4]) + 0x10));
        SetRam16(c.a[0] + 0x24, static_cast<uint16_t>(kFourth));
        SetRam8(kPerfect4, 1);
        c.a[1] = InRegister(kFourth);
        c.pc = 0x05B358;
        c.cycles += 60;
        return true;
    }
    // ... the counts counted down (05B420: their places times 4 set first; 05B464: each player's, 05B49E)
    bool CountsSetFour(M68K &c) { // 05B44C
        if (g_four) {
            SetRam16(c.a[0] + 0x12, 0x0C);
        }
        return false;
    }
    bool CountDownFour(M68K &c) { // 05B492 (after the three's)
        if (g_four && Ram8(kFourth) != 0) {
            CallKeeping(c, 0x05B49E, [&] {
                SetLow16(c.d[0], 0x0C);
                c.a[1] = c.a[0] + 0x10;
            });
        }
        return false;
    }
    // Each seat's results (05B5DE: A1 its record, A2 its line's place, A3 its count, A6 its objects; 05B64C): the
    // three's moved, the fourth's after them
    template <int kPlace> bool ResultsAtFour(M68K &c) { // 05B608, 05B62C, 05B644 (bsr $5B64C)
        if (g_four) {
            c.a[2] = Moved(c.a[2], kPlace, kPlace);
        }
        return false;
    }
    bool ResultsFour(M68K &c) { // 05B646 (after the three's)
        if (g_four && Ram8(kFourth) != 0) {
            const uint32_t judge = 0xFF0000u | Ram16(c.a[0] + 0x24);
            CallKeeping(c, 0x05B64C, [&] {
                c.a[1] = InRegister(kFourth);
                c.a[2] = Moved(0x90B5CC, 2, 3);
                c.a[3] = judge + 0x10;
                c.a[6] = c.a[0] + 0x4E;
            });
        }
        return false;
    }
    // Each seat's words (05B55E: the number at +40 and the place, by 000A58)
    template <int kPlace> bool ResultWordsFour(M68K &c) { // 05B57A, 05B5A2, 05B5CA (jsr $A58)
        if (!g_four) {
            return false;
        }
        WordsOf(c, 0x000A58, kPlace, kPlace, true);
        c.pc += 6;
        return true;
    }
    // (the fourth's as 05B55E begins, once a pass: 05B5DC, its rts, is the inner 05B5D0's and 05B5DE's too)
    bool ResultWordsLastFour(M68K &c) { // 05B55E
        if (g_four && Ram8(kFourth) != 0) {
            const Kept kept(c);
            SetLow16(c.d[1], static_cast<uint16_t>(Ram16(c.a[0] + 0x40) + 2));
            WordsOf(c, 0x000A58, 2, 3, true);
            SetLow16(c.d[1], static_cast<uint16_t>((Ram16(c.a[0] + 0x40) >> 8) + 2)); // (its lines, as 05B5BA queues)
            WordsOf(c, 0x00096E, 2, 3, true);
            kept.Put(c);
            SetRam8(kFourth + 0x24, static_cast<uint8_t>((static_cast<int8_t>(Ram8(kFourth + 0x24)) - 1) >> 1));
        }
        return false;
    }
    // The text queue (0012AE puts a routine's and a number on it; 01068E draws each, 0106B8): a seat's results lines
    // (1B-1D: 00096E's) and its PERFECT (1E-20) moved to its column, the fourth's PERFECT the third's (kPerfect4)
    bool QueuedFour(M68K &c) { // 0106B8 (movea.l $106C0(pc,d0.w),a0)
        if (!g_four || (c.d[0] & 0xFFFF) != 0) {
            return false;
        }
        const int number = static_cast<int>(c.d[1] & 0xFF);
        int place = -1;
        if (number >= 0x1B && number <= 0x1D) {
            place = number - 0x1B;
        } else if (number >= 0x1E && number <= 0x20) {
            place = number - 0x1E;
            if (number == 0x20 && Ram8(kPerfect4) != 0) {
                SetRam8(kPerfect4, 0);
                place = 3;
            }
        }
        if (place < 0) {
            return false;
        }
        WordsOf(c, 0x00096E, std::min(place, 2), place, true);
        c.a[7] += 4; // (the return to 01068E pushed)
        c.pc = 0x01068E;
        return true;
    }
    // --- An empty seat's panel cleared (05AE9E: for each place not in the game, 0012AE's 4 with 000AFA's E, F or 10:
    // 16 columns by 4 rows from its column of 16): with four, its panel's 12 columns, and the fourth's too
    constexpr uint16_t kFourthSeat = kFourthMark | 0x10; // (10 marked as the fourth's: 000AFA's own index takes the word)
    bool SeatClearedFour(M68K &c) { // 000AFA (D1 the entry)
        const auto entry = static_cast<uint16_t>(c.d[1]);
        if (!g_four || !((entry >= 0x0E && entry <= 0x10) || entry == kFourthSeat)) {
            return false;
        }
        Blanked(c, TextAt(kPanelColumns * (entry == kFourthSeat ? 3 : entry - 0x0E), 0), kPanelColumns, 4);
        Return(c);
        c.cycles += 400;
        return true;
    }
    bool EmptySeatsFour(M68K &c) { // 05AEEE (rts)
        if (g_four && !(Ram8(kMaskIn) & 8)) {
            CallKeeping(c, 0x0012AE, [&] {
                c.d[0] = 4;
                c.d[1] = kFourthSeat;
            });
        }
        return false;
    }
} // namespace

void RegisterFourContest() {
    AddHook(HookAt(0x000AFA), "SeatClearedFour", SeatClearedFour);
    AddHook(HookAt(0x05AEEE), "EmptySeatsFour", EmptySeatsFour);
    AddHook(HookAt(0x05A8DA), "SeatsRunFour", SeatsRunFour);
    AddHook(HookAt(0x05A9E0), "SeatedFour", SeatedFour);
    AddHook(HookAt(0x05AACC), "StartedFour", StartedFour);
    AddHook(HookAt(0x05AB62), "StartedAgainFour", StartedAgainFour);
    AddHook(HookAt(0x05AC6E), "SeatFour", SeatFour);
    AddHook(HookAt(0x05AD92), "EatControlsFour", EatControlsFour);
    AddHook(HookAt(0x05B3C4), "CountAtFour", CountAtFour<0x05B3DA, 2>);
    AddHook(HookAt(0x05B3EE), "CountAtFour", CountAtFour<0x05B3DA, 2>);
    AddHook(HookAt(0x05B408), "CountAtFour", CountAtFour<0x05B3DA, 2>);
    AddHook(HookAt(0x05B726), "CountAtFour", CountAtFour<0x05B77C, 2>);
    AddHook(HookAt(0x05B6E4), "IconsAtFour", IconsAtFour);
    AddHook(HookAt(0x05B380), "WinnerFour", WinnerFour);
    AddHook(HookAt(0x05B44C), "CountsSetFour", CountsSetFour);
    AddHook(HookAt(0x05B492), "CountDownFour", CountDownFour);
    AddHook(HookAt(0x05B608), "ResultsAtFour", ResultsAtFour<0>);
    AddHook(HookAt(0x05B62C), "ResultsAtFour", ResultsAtFour<1>);
    AddHook(HookAt(0x05B644), "ResultsAtFour", ResultsAtFour<2>);
    AddHook(HookAt(0x05B646), "ResultsFour", ResultsFour);
    AddHook(HookAt(0x05B57A), "ResultWordsFour", ResultWordsFour<0>);
    AddHook(HookAt(0x05B5A2), "ResultWordsFour", ResultWordsFour<1>);
    AddHook(HookAt(0x05B5CA), "ResultWordsFour", ResultWordsFour<2>);
    AddHook(HookAt(0x05B55E), "ResultWordsLastFour", ResultWordsLastFour);
    AddHook(HookAt(0x0106B8), "QueuedFour", QueuedFour);
}

} // namespace cps2recomp
