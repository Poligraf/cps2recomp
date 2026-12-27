// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the enemies' looking at it and their blows reaching it.
//
// The enemies name the three records by address: they go after one in turn (their +CC or +C7: 0, 1, 2), the nearest
// (003898: by who is in the game, the three's x) or one at random (003D16: a table by who is in the game), and the
// one that last hit them (0040DC: a table of the three by its place times 4); a target's place is kept (+C3) and its
// record (+3A, by a table of the three's offsets, 003D7A). Whether a player is in front of or behind them is asked of
// the three by name (005590, 005606). Their blows, grabs and the like go through the three records one after another
// (from A5+3E1C, 0xE0 each, D7 the count: 00841C and five more), two from a player that turns each frame (A5-5E) and
// back to the first after the third (008DCE, 00908E); a player's blow goes through the others (0091E2), and a thing in
// flight with a +70 through the players (009C6C). Here the fourth is a fourth in each.
#include "four.h"

#include <algorithm>
#include <bit>
#include <cstdlib>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    // --- In turn: its count (moveq #2,dN: one more) and the third's place (lea 0x3FDC(a5),a1 and the field cleared:
    // the third's then the fourth's)
    template <int kCountReg> bool TurnCountFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        c.d[kCountReg] = 3; // (moveq)
        c.pc += 2;
        c.cycles += 4;
        return true;
    }
    template <uint32_t kField, uint32_t kNext> bool TurnThirdFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        const uint8_t turn = static_cast<uint8_t>(c.d[6]);
        if (turn == 2) {
            c.a[1] = InRegister(Player(2));
            SetRam8(c.a[0] + kField, 3);
        } else {
            c.a[1] = InRegister(kFourth);
            SetRam8(c.a[0] + kField, 0);
            SetLow8(c.d[6], 3);
        }
        c.pc = kNext;
        c.cycles += 20;
        return true;
    }

    // --- The nearest of those in the game (003898: D6 its place, or -1), then the target taken (003D32)
    bool NearestFour(M68K &c) { // 003D00 (bpl $3D32, after bsr $3898)
        if (!FourthIn()) {
            return false;
        }
        const auto x = static_cast<int16_t>(Ram16(c.a[0] + 4));
        const int dist4 = std::abs(static_cast<int16_t>(Ram16(kFourth + 4)) - x);
        auto place = static_cast<int8_t>(c.d[6]);
        if (place < 0 || dist4 < std::abs(static_cast<int16_t>(Ram16(Player(place) + 4)) - x)) {
            place = 3;
            SetLow8(c.d[6], 3);
        }
        c.pc = 0x003D32;
        c.cycles += 10;
        return true;
    }
    // ... one at random (003D16: a table by who is in the game; none, no target): the fourth one time in as many as
    // are in the game
    bool RandomFour(M68K &c) { // 003D16
        if (!FourthIn()) {
            return false;
        }
        const int three = std::popcount(static_cast<unsigned>(Ram8(kMaskIn) & 7));
        CallKeeping(c, 0x000F98); // (the game's random numbers, A5-1C42)
        if (three == 0 || Ram8(kVars - 0x1C42) % (three + 1) == 0) {
            SetLow8(c.d[6], 3);
            c.pc = 0x003D32;
            c.cycles += 60;
            return true;
        }
        return false;
    }
    bool TargetFour(M68K &c) { // 003D3C (adda.w $3D7A(pc,d6.w),a1: D6 the place times 2)
        if (!g_four || (c.d[6] & 0xFFFF) != 6) {
            return false;
        }
        c.a[1] = InRegister(kFourth);
        c.pc = 0x003D40;
        c.cycles += 14;
        return true;
    }
    // ... the one that hit it (0040DC: +7E its place times 4)
    bool HitByFour(M68K &c) { // 0040E0 (move.w $40F0(pc,d1.w),0x3A(a0))
        if (!g_four || (c.d[1] & 0xFFFF) != 0x0C) {
            return false;
        }
        SetRam16(c.a[0] + 0x3A, static_cast<uint16_t>(kFourth));
        c.pc = 0x0040E6;
        c.cycles += 18;
        return true;
    }

    // --- A player in front (005590: D0 the way it faces, D1 its x, D3 its y; -1 when one is near in that way) or one
    // ahead (005606: -1 when every one is behind)
    bool InFrontFour(M68K &c) { // 00559A (move.b -0x3E(a5),d6)
        if (!FourthIn()) {
            return false;
        }
        const auto way = static_cast<int16_t>(c.d[0]);
        const auto dx = static_cast<int16_t>(Ram16(kFourth + 4) - static_cast<uint16_t>(c.d[1]));
        const auto dy = static_cast<uint16_t>(Ram16(kFourth + 8) - static_cast<uint16_t>(c.d[3]) + 8);
        if ((dx ^ way) >= 0 && dy <= 0x10) {
            c.d[0] = 0xFFFFFFFF;
            Return(c);
            return true;
        }
        return false;
    }
    bool AheadFour(M68K &c) { // 005610 (move.b -0x3E(a5),d6)
        if (!FourthIn()) {
            return false;
        }
        const auto way = static_cast<int16_t>(c.d[0]);
        const auto dx = static_cast<int16_t>(Ram16(kFourth + 4) - static_cast<uint16_t>(c.d[1]));
        if ((dx ^ way) >= 0) {
            Return(c); // (D0 as it is: one is ahead)
            return true;
        }
        return false;
    }

    // ... from the one whose turn it is, back to the first after the last: four of them, the fourth's after the third's
    template <int kD, uint32_t kSize> bool TurnRecordsCountFour(M68K &c) { // (moveq #2,dN or move.w #2,dN)
        if (!g_four) {
            return false;
        }
        if (kSize == 2) {
            c.d[kD] = 3; // (moveq)
        } else {
            SetLow16(c.d[kD], 3); // (move.w)
        }
        c.pc += kSize;
        c.cycles += 4 + 2 * kSize;
        return true;
    }
    template <int kA, uint32_t kNext> bool TurnRecordsFour(M68K &c) { // (the test for the third's end)
        if (!g_four) {
            return false;
        }
        if (Is(c.a[kA], kPastThird)) {
            c.a[kA] = InRegister(kFourth);
        } else if (Is(c.a[kA], kFourth + kPlayerSize)) {
            c.a[kA] = InRegister(Player(0));
        } else {
            return false;
        }
        c.pc = kNext;
        c.cycles += 16;
        return true;
    }
    // --- The enemies' director (0526DA: the thirds of the screen those taking part are in, a bit each in D6, for where
    // the enemies stand, A5+19A) and the span of those in the game (052726: their largest and least x, A5+1A2, +1A4,
    // which the enemies turn to face, 004160), each a jump by the three's bits: of all four with the fourth
    bool BandsFour(M68K &c) { // 0526DA
        const uint8_t part = Ram8(kMaskPart);
        if (!g_four || !(part & 8)) {
            return false;
        }
        uint32_t bands = 0;
        for (int p = 0; p < 4; p++) {
            if (part & (1 << p)) {
                const auto x = static_cast<int16_t>(Ram16(Record(p) + 4) - Ram16(kVars - 0x574));
                bands |= 1u << (x >= 0x100 ? 1 : x >= 0x80 ? 2 : 3);
            }
        }
        c.d[6] = bands;
        Return(c);
        return true;
    }
    bool SpanFour(M68K &c) { // 052726
        const uint8_t in = Ram8(kMaskIn);
        if (!g_four || !(in & 8)) {
            return false;
        }
        auto most = static_cast<int16_t>(Ram16(kFourth + 4)), least = most;
        for (int p = 0; p < 3; p++) {
            if (in & (1 << p)) {
                const auto x = static_cast<int16_t>(Ram16(Player(p) + 4));
                most = std::max(most, x);
                least = std::min(least, x);
            }
        }
        SetRam16(kVars + 0x1A2, static_cast<uint16_t>(most));
        SetRam16(kVars + 0x1A4, static_cast<uint16_t>(least));
        Return(c);
        return true;
    }

    // --- The rider (04AE52 on): the side it comes from by the players' x and the lanes they hold (04AF94, each in the
    // game), how far it goes before it charges (04B112: to the nearest ahead of it, or none ahead), and the lane it
    // charges in (04B2A6, each in the game): the fourth's too
    bool RiderSideFour(M68K &c) { // 04AF06 (after the third's)
        if (!FourthIn()) {
            return false;
        }
        const uint32_t a1 = c.a[1];
        c.a[1] = InRegister(kFourth);
        Bsr(c, 0x04AF94);
        c.a[1] = a1;
        return false;
    }
    template <bool kRight> bool RiderAheadFour(M68K &c) { // 04B162, 04B1BE (after the third's)
        if (!FourthIn()) {
            return false;
        }
        const auto x = static_cast<int16_t>(Ram16(kFourth + 4)), at = static_cast<int16_t>(c.d[0]);
        if (kRight ? at >= x : at <= x) {
            c.pc = 0x04B17C; // (one is not ahead of it: it goes a short way)
            return true;
        }
        const auto third = static_cast<int16_t>(c.d[3]);
        if (kRight ? x < third : x > third) {
            SetLow16(c.d[3], static_cast<uint16_t>(x));
        }
        return false;
    }
    bool RiderLaneFour(M68K &c) { // 04B218 (after the third's)
        if (!FourthIn()) {
            return false;
        }
        const uint32_t a1 = c.a[1], d0 = c.d[0];
        c.a[1] = InRegister(kFourth);
        c.d[0] = 3;
        Bsr(c, 0x04B2A6);
        c.a[1] = a1;
        c.d[0] = d0;
        return false;
    }

    // --- A horse with nobody on it looks at one player a frame for one to get on (020606: the record by its +A0, 0,
    // E0, 1C0, then 0 again): the fourth's after the third's
    bool HorseFour(M68K &c) { // 020628 (move.w d1,0xA0(a0): D1 the next, A6 this frame's)
        if (!g_four) {
            return false;
        }
        if (Is(c.a[6], kPastThird)) {
            c.a[6] = InRegister(kFourth);
            SetLow16(c.d[1], 0);
        } else if (Is(c.a[6], Player(2))) {
            SetLow16(c.d[1], 0x2A0); // (the fourth's next: kPastThird, made the fourth's above)
        }
        return false;
    }
} // namespace

void RegisterFourEnemies() {
    AddHook(HookAt(0x003AE0), "TurnCountFour", TurnCountFour<5>);
    AddHook(HookAt(0x003B06), "TurnThirdFour", TurnThirdFour<0xCC, 0x003B0E>);
    AddHook(HookAt(0x00404A), "TurnCountFour", TurnCountFour<5>);
    AddHook(HookAt(0x004070), "TurnThirdFour", TurnThirdFour<0xCC, 0x004078>);
    AddHook(HookAt(0x0044BA), "TurnCountFour", TurnCountFour<5>);
    AddHook(HookAt(0x0044E4), "TurnThirdFour", TurnThirdFour<0xC7, 0x0044EC>);
    AddHook(HookAt(0x00453A), "TurnCountFour", TurnCountFour<5>);
    AddHook(HookAt(0x004560), "TurnThirdFour", TurnThirdFour<0xC7, 0x004568>);
    AddHook(HookAt(0x00460C), "TurnCountFour", TurnCountFour<5>);
    AddHook(HookAt(0x004636), "TurnThirdFour", TurnThirdFour<0xC7, 0x00463E>);
    AddHook(HookAt(0x003D00), "NearestFour", NearestFour);
    AddHook(HookAt(0x003D16), "RandomFour", RandomFour);
    AddHook(HookAt(0x003D3C), "TargetFour", TargetFour);
    AddHook(HookAt(0x0040E0), "HitByFour", HitByFour);
    AddHook(HookAt(0x00559A), "InFrontFour", InFrontFour);
    AddHook(HookAt(0x005610), "AheadFour", AheadFour);
    AddHook(HookAt(0x00843A), "RecordsFour", RecordsAfterFour<1, 7, 0x00841C>);
    AddHook(HookAt(0x00876E), "RecordsFour", RecordsAfterFour<1, 7, 0x008740>);
    AddHook(HookAt(0x008B8C), "RecordsFour", RecordsAfterFour<1, 7, 0x008B68>);
    AddHook(HookAt(0x0094BE), "RecordsFour", RecordsAfterFour<1, 7, 0x009492>);
    AddHook(HookAt(0x009A2C), "RecordsFour", RecordsAfterFour<1, 7, 0x009A0A>);
    AddHook(HookAt(0x009E40), "RecordsFour", RecordsAfterFour<1, 7, 0x009E2C>);
    // (a player's blow at the others, 0091E2, and a thing in flight with +70 at the players, 009C6C: the fourth's too)
    AddHook(HookAt(0x00920E), "ThirdThenFour", ThirdThenFour<1, 7, 0x0091EA>);
    AddHook(HookAt(0x009C8A), "ThirdThenFour", ThirdThenFour<1, 7, 0x009C74>);
    // (a barrier holding the players back, 054990; a player's close blow by who is near, 01D0B8)
    AddHook(HookAt(0x05499A), "ThirdThenFour", ThirdThenFour<1, 6, 0x054996>);
    AddHook(HookAt(0x01D110), "ThirdThenFour", ThirdThenFour<1, 4, 0x01D0C0>);
    AddHook(HookAt(0x0526DA), "BandsFour", BandsFour);
    AddHook(HookAt(0x052726), "SpanFour", SpanFour);
    AddHook(HookAt(0x04AF06), "RiderSideFour", RiderSideFour);
    AddHook(HookAt(0x04B162), "RiderAheadFour", RiderAheadFour<true>);
    AddHook(HookAt(0x04B1BE), "RiderAheadFour", RiderAheadFour<false>);
    AddHook(HookAt(0x04B218), "RiderLaneFour", RiderLaneFour);
    AddHook(HookAt(0x020628), "HorseFour", HorseFour);
    AddHook(HookAt(0x008DC4), "TurnRecordsCountFour", TurnRecordsCountFour<7, 2>);
    AddHook(HookAt(0x008DF6), "TurnRecordsFour", TurnRecordsFour<1, 0x008E02>);
    AddHook(HookAt(0x009082), "TurnRecordsCountFour", TurnRecordsCountFour<7, 4>);
    AddHook(HookAt(0x0090A6), "TurnRecordsFour", TurnRecordsFour<0, 0x0090B2>);
}

} // namespace cps2recomp
