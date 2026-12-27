// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): its own entries of the game's tables of three by the place.
//
// Much of what the game keeps for each player is a table of three in work RAM by the place (the record's +22), or by
// the place times 4 (+7C, as the task's +20 is made): what its panel is to show, its score, its lives, the score of its
// next life, what it picks up for the round's tally. The fourth's entry would be past the third's, in what comes after
// (other variables, the pools' free lists): here each is its own (four.h), at the instruction that takes the table's
// address, as a base made so that the game's own index lands on it.
//
// Its panel itself is four_panel.cpp's.
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    constexpr uint16_t kPlace4 = 3, kPlace4x4 = 0x0C;

    bool Is4x4(uint32_t reg) {
        return g_four && (reg & 0xFFFF) == kPlace4x4;
    }
    void BossesEmptied(); // (below)

    // --- What its panel is to show. 000F76 gives the place's next entry (16 bytes, A4) of its ring (A5-B28 by the
    // place times 0x100), its next place in its panel's entry (A5+290 by the place times 0x20); 002966 the same, with
    // a word of 1 written first. D0 the place times 4.
    bool EventFour(M68K &c) { // 000F76 (lsl.w #3,d0)
        if (!Is4x4(c.d[0])) {
            return false;
        }
        const uint16_t at = Ram16(kPanel4 + 8);
        SetRam16(kPanel4 + 8, static_cast<uint16_t>((at + 0x10) & 0xFF));
        SetLow16(c.d[0], 0x300);
        SetLow16(c.d[5], static_cast<uint16_t>(0x300 + at));
        SetLow16(c.d[6], static_cast<uint16_t>((at + 0x10) & 0xFF));
        c.a[4] = InRegister(kEvents4 + at);
        Return(c);
        return true;
    }
    bool EventOneFour(M68K &c) { // 002966 (lea 0x290(a5),a2)
        if (!Is4x4(c.d[0])) {
            return false;
        }
        const uint16_t at = Ram16(kPanel4 + 8);
        SetRam16(kEvents4 + at, 1);
        SetLow16(c.d[0], static_cast<uint16_t>(0x300 + at));
        SetLow16(c.d[4], static_cast<uint16_t>((at + 8) & 0xFF));
        SetRam16(kPanel4 + 8, static_cast<uint16_t>((at + 8) & 0xFF));
        c.a[2] = InRegister(kPanel4 + 8);
        c.a[4] = InRegister(kEvents4 + at + 2);
        Return(c);
        return true;
    }
    // --- Its score. 000D34 adds points (D1: the place times 4 in its low byte) to the place's score (A5-70 by it, the
    // score's end, added to backwards), gives a life at the score of the next (A5-34 by it; the lives A5-65 by the
    // place), puts the top score's mark by the player who has it (A5-75, places by the place: four_panel.cpp) and
    // draws the score (000E9C: four_panel.cpp).
    bool ScoreFour(M68K &c) { // 000D56 (lea -0x70(a5),a4)
        if (!Is4x4(c.d[0])) {
            return false;
        }
        c.a[4] = InRegister(kScore4 + 4);
        c.pc = 0x000D5C;
        c.cycles += 16;
        return true;
    }
    bool ExtendFour(M68K &c) { // 000D72 (lea -0x34(a5),a1: indexed by D0 after)
        if (!Is4x4(c.d[0])) {
            return false;
        }
        c.a[1] = InRegister(kExtend4 - kPlace4x4);
        c.pc = 0x000D76;
        c.cycles += 8;
        return true;
    }
    bool ExtendLifeFour(M68K &c) { // 000DCA (lea -0x65(a5),a1: indexed by D5, the place, after)
        if (!g_four || (c.d[5] & 0xFFFF) != kPlace4) {
            return false;
        }
        c.a[1] = InRegister(kLives4 - kPlace4);
        c.pc = 0x000DCE;
        c.cycles += 8;
        return true;
    }
    // --- Its lives: one less as it is beaten (01ABF4: A5-65 by the place), and set as it joins or plays on (00C086:
    // by its task's place); its score cleared as it joins (00C2E4: A5-74 by the place times 4)
    bool LifeLostFour(M68K &c) { // 01ABFC (adda.w d0,a1)
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        c.a[1] = InRegister(kLives4);
        c.pc = 0x01ABFE;
        c.cycles += 8;
        return true;
    }
    bool LivesJoinFour(M68K &c) { // 00C08A (adda.w 0x20(a6),a4)
        if (!g_four || !IsTask4(c.a[6])) {
            return false;
        }
        c.a[4] = InRegister(kLives4);
        c.pc = 0x00C08E;
        c.cycles += 12;
        return true;
    }
    bool ScoreJoinFour(M68K &c) { // 00C2E4 (lea -0x74(a5),a1: indexed by D0 after)
        if (!Is4x4(c.d[0]) || !IsTask4(c.a[6])) {
            return false;
        }
        c.a[1] = InRegister(kScore4 - kPlace4x4);
        c.pc = 0x00C2E8;
        c.cycles += 8;
        return true;
    }
    // 019642 starts a game: the three's lives (A5-1C53's), the score of their next life (D0)
    bool GameStartFour(M68K &c) { // 0196A4 (bsr $19872)
        if (g_four) {
            SetRam8(kLives4, static_cast<uint8_t>(c.d[1]));
            SetRam32(kExtend4, c.d[0]);
            SetRam32(kScore4, 0);
            BossesEmptied();
        }
        return false;
    }

    // --- The bosses it beats, for the ending's tally (four_bosses.cpp). 011C0C puts each on its player's list (A5-784
    // its next place by the place times 4, the boss's +7E; two words down: the boss's +5E, then A5+1DE; A5-790 how
    // many); 00BF9E empties the place's list as it joins, 01965A all three as a game starts. The fourth's its own
    // (four.h), 16 at most.
    void BossesEmptied() {
        SetRam32(kBossAt4, kBossListEnd4);
        SetRam16(kBossCount4, 0);
    }
    bool PickedFour(M68K &c) { // 011C0C (lea -0x784(a5),a3)
        if (!g_four || Ram16(c.a[0] + 0x7E) != kPlace4x4) {
            return false;
        }
        uint32_t at = Ram32(kBossAt4);
        if (at >= kBossList4 + 4 && at <= kBossListEnd4) {
            at -= 2;
            SetRam16(at, Ram16(c.a[0] + 0x5E));
            at -= 2;
            SetRam16(at, Ram16(kVars + 0x1DE));
            SetRam32(kBossAt4, at);
            SetRam16(kBossCount4, static_cast<uint16_t>(Ram16(kBossCount4) + 1));
        }
        Return(c);
        return true;
    }
    bool PickedJoinFour(M68K &c) { // 00BF9E (move.w 0x20(a6),d1)
        if (!g_four || !IsTask4(c.a[6])) {
            return false;
        }
        BossesEmptied();
        c.pc = 0x00BFB8;
        c.cycles += 40;
        return true;
    }
} // namespace

void RegisterFourTables() {
    AddHook(HookAt(0x000F76), "EventFour", EventFour);
    AddHook(HookAt(0x002966), "EventOneFour", EventOneFour);
    AddHook(HookAt(0x000D56), "ScoreFour", ScoreFour);
    AddHook(HookAt(0x000D72), "ExtendFour", ExtendFour);
    AddHook(HookAt(0x000DCA), "ExtendLifeFour", ExtendLifeFour);
    AddHook(HookAt(0x01ABFC), "LifeLostFour", LifeLostFour);
    AddHook(HookAt(0x00C08A), "LivesJoinFour", LivesJoinFour);
    AddHook(HookAt(0x00C2E4), "ScoreJoinFour", ScoreJoinFour);
    AddHook(HookAt(0x0196A4), "GameStartFour", GameStartFour);
    AddHook(HookAt(0x011C0C), "PickedFour", PickedFour);
    AddHook(HookAt(0x00BF9E), "PickedJoinFour", PickedJoinFour);
}

} // namespace cps2recomp
