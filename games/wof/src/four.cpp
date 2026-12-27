// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate: a fourth player (the Board page's Players, "Four, one chute" or "Four, a chute each"), as
// Cadillacs and Dinosaurs has one (games/dino/src/four.cpp). The game is made for three: three player records of 0xE0
// from FFBE1C, three task records of 0x80 that run their joining, choosing and playing (A5-378, -2F8, -278: 00BE24),
// three coin chutes, and most of what it does for each player written out once for each, by name, or a table of
// three by the record's place (+22). The board reads a fourth player's stick, buttons, coin and Start all the same
// (F1C002, as the third's at F1C000), so what is missing is all in the program. four.h has where the fourth's own are.
//
// With three players or two none of this does anything: the game runs as the board does.
#include "four.h"

#include <bit>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    // --- Its place in memory. The last pool of objects (FFF03C, 0x14 entries of 0xC0) is cleared (0198A2), its free
    // list made (0199CC: from its first entry up, so the last given out first) and its entries looked through (0270B0,
    // 04E3F0) from its fourth entry on while four play is on: the first three are the fourth's.
    bool PoolClear(M68K &c) { // 0198AA (bra, A0 the pool, D7 its longs less one)
        if (g_four && Is(c.a[0], kPool)) {
            c.a[0] += kKept;
            c.d[7] -= kKept / 4;
        }
        return false;
    }
    bool PoolList(M68K &c) { // 0199DC (bsr $199EA, A0 the pool, D7 its entries less one)
        if (g_four && Is(c.a[0], kPool)) {
            c.a[0] += kKept;
            c.d[7] -= kKept / kPoolEntry;
        }
        return false;
    }
    template <int kReg, int kCount, uint32_t kLoop> bool PoolLook(M68K &c) { // 0270B4, 04E3F4 (the count's move)
        if (!g_four) {
            return false;
        }
        c.a[kReg] += kKept;
        const auto count = static_cast<uint16_t>(0x13 - kKept / kPoolEntry);
        if (kLoop == 0x0270B6) {
            c.d[kCount] = count; // (moveq)
        } else {
            SetLow16(c.d[kCount], count); // (move.w)
        }
        c.pc = kLoop;
        c.cycles += 8;
        return true;
    }
    // 019744 clears the game's memory (0198DC), each record's +20-23 (the character and the place) kept: the fourth's
    // too
    bool KeepFour(M68K &) { // 019758 (bsr $198DC)
        if (g_four) {
            SetRam32(kKeep4, Ram32(kFourth + 0x20));
        }
        return false;
    }
    bool KeptFour(M68K &) { // 01975C
        if (g_four) {
            SetRam32(kFourth + 0x20, Ram32(kKeep4));
        }
        return false;
    }
    // 0197A0 gives each record its place (+22) and its place times 4 (+7C): the fourth's 3 and 0C
    bool PlaceFour(M68K &) { // 0197C4 (rts)
        if (g_four) {
            SetRam16(kFourth + 0x7C, 0x0C);
            SetRam16(kFourth + kPlace, 3);
        }
        return false;
    }

    // --- The controls. 000664 reads the board's (the first two's from 800000, the third's from F1C000 into A5-1C78,
    // each with the three frames before's after it, and the Start buttons into A5-1C82, the third's bit 2). The
    // fourth's too, its Start bit 3 (which is 800018's bit 7 else: no code reads it but for the fourth's place).
    bool ReadFour(M68K &c) { // 0006DC (rts)
        if (!g_four) {
            return false;
        }
        const uint8_t pressed = static_cast<uint8_t>(~c.Read(0xF1C003, 0));
        SetRam32(kIn4, (Ram32(kIn4) >> 8) | (static_cast<uint32_t>(pressed) << 24));
        SetRam8(kStarts, static_cast<uint8_t>((Ram8(kStarts) & ~8) | (pressed & 0x80 ? 8 : 0)));
        return false;
    }
    // 0012CA: the place whose Start was just pressed (1-3, 0 none): 4 for the fourth's
    bool StartFour(M68K &c) { // 0012F2 (rts)
        if (g_four && (c.d[0] & 0xFFFF) == 0 && (c.d[1] & 8) != 0) {
            SetLow16(c.d[0], 4);
        }
        return false;
    }

    // --- Its coin chute. 00728E makes each chute's last four frames of its coin (+0, 0072E0) and counts its coins
    // (007348, A0 the chute, A1 the one its credits go to: each its own, or the first's with one chute). The fourth's
    // after the third's, its coins and credits as the third's are set up (+4, +5).
    bool ChuteFour(M68K &c) { // 0072BA, 0072DA (bsr $73CC, after the three's)
        if (!g_four) {
            return false;
        }
        const uint32_t in = Ram32(kIn4);
        uint16_t bits = 0;
        for (int f = 3; f >= 0; f--) { // (the oldest first, as 0072E0 makes them)
            bits = static_cast<uint16_t>((bits << 1) | ((in >> (24 - 8 * f) >> 6) & 1));
        }
        SetRam16(kChute4, bits);
        SetRam16(kChute4 + 4, Ram16(kChute + 2 * kChuteSize + 4));
        const bool each = Ram8(kChuteEach) != 0;
        CallKeeping(c, 0x007348, [&] {
            c.a[0] = InRegister(kChute4);
            c.a[1] = InRegister(each ? kChute4 : kChute);
        });
        return false;
    }

    // --- The players' task (00B86E): it clears the three task records and gives each its place and its chute's
    // credits (+78), then each frame runs each one's (00BE24, A6 the task, A0 the player's record), the third's when
    // three play. The fourth's after it.
    bool TaskMadeFour(M68K &) { // 00B8A8 (the places given)
        if (!g_four) {
            return false;
        }
        for (uint32_t i = 0; i < kTaskSize; i += 4) {
            SetRam32(kTask4 + i, 0);
        }
        SetRam16(kTask4 + kTaskPlace, 3);
        SetRam32(kTask4 + kTaskChute, Ram8(kChuteEach) ? kChute4 + 8 : kChute + 8);
        return false;
    }
    bool TaskFour(M68K &c) { // 00B916 (after the third's)
        if (!g_four || Ram8(kVars - 0x58) != 0) {
            return false;
        }
        CallKeeping(c, 0x00BE24, [&] {
            c.a[6] = InRegister(kTask4);
            c.a[0] = InRegister(kFourth);
        });
        return false;
    }
    // --- 002112 starts the record of each place in the game (A5-3E): the fourth's too
    bool StartRecordsFour(M68K &c) { // 002156 (movea.l (a7)+,a0)
        if (FourthIn()) {
            CallKeeping(c, 0x00301E, [&] {
                c.a[0] = InRegister(kFourth);
                SetRam16(kFourth, 0x101);
            });
        }
        return false;
    }

    // --- Its start in a round. 012768 starts each player in the game (001D68: its health the one carried, A5-3A by the
    // place, or 0x68; its panel's entry, A5+288 by the place, told it): the fourth's after them, its own carried and
    // panel. 00AFC8 and 01751A carry each one's health to the next round.
    bool RoundStartFour(M68K &c) { // 01279E (bsr $12F78)
        if (FourthIn()) {
            CallKeeping(c, 0x001D68, [&] { c.a[0] = InRegister(kFourth); });
        }
        return false;
    }
    bool CarriedFour(M68K &c) { // 001D76 (adda.w d0,a1)
        if (!IsFourth(c.a[0])) {
            return false;
        }
        c.a[1] = InRegister(kCarry4);
        c.pc = 0x001D78;
        c.cycles += 8;
        return true;
    }
    bool PanelFour(M68K &c) { // 001DCC (adda.w d2,a1)
        if (!IsFourth(c.a[0])) {
            return false;
        }
        c.a[1] = InRegister(kPanel4);
        c.pc = 0x001DCE;
        c.cycles += 8;
        return true;
    }
    bool CarryFour(M68K &) { // 00AFF8 (after the three's: their record's first byte set)
        if (g_four && Ram8(kFourth) != 0) {
            SetRam16(kCarry4, static_cast<uint16_t>(Ram16(kFourth + 0x82) | 0x8000));
        }
        return false;
    }
    bool CarryAllFour(M68K &) { // 01752A (after the three's)
        if (g_four) {
            SetRam16(kCarry4, Ram16(kFourth + 0x82));
        }
        return false;
    }
    // 00B200 readies each record in play for the round (00B21E); 00B2DE then puts those taking part where they stand,
    // in order (two places from 00B2BA, or three from 00B2C2 with all three): with the fourth taking part, four places
    bool ReadyFour(M68K &c) { // 00B212 (after the three's)
        if (g_four) {
            CallKeeping(c, 0x00B21E, [&] { c.a[0] = InRegister(kFourth); });
        }
        return false;
    }
    bool StandFour(M68K &c) { // 00B2DE (moveq #2,d1)
        const uint8_t part = Ram8(kMaskPart) & 0x0F;
        if (!g_four || (part & 8) == 0) {
            return false;
        }
        static constexpr uint16_t kAt[4][4][2] = {
            {{0x30, 0x30}},
            {{0x30, 0x30}, {0x150, 0x30}},
            {{0x30, 0x30}, {0xB8, 0x60}, {0x150, 0x30}},
            {{0x30, 0x30}, {0x88, 0x60}, {0xF8, 0x60}, {0x150, 0x30}},
        };
        const int n = std::popcount(part);
        int k = 0;
        for (int place = 0; place < 4; place++) {
            if (part & (1 << place)) {
                SetRam16(Record(place) + 4, kAt[n - 1][k][0]);
                SetRam16(Record(place) + 8, kAt[n - 1][k][1]);
                k++;
            }
        }
        c.pc = 0x00B2FE;
        c.cycles += 120;
        return true;
    }

    // --- Its controls in play (A5-44, -42, -40 by the place: this frame's byte, the last's after it, 0103A0; button 1
    // made to fire on its own while held with the board's autofire, A5-1C70 bit 2), given its record's +A0 as it is run
    bool PlayControlsFour(M68K &) { // 010414, 010428 (rts)
        if (!g_four) {
            return false;
        }
        const uint8_t last = Ram8(kCtl4);
        uint8_t now = static_cast<uint8_t>(Ram32(kIn4) >> 24);
        if ((Ram8(kVars - 0x1C70) & 4) && (now & 0x10)) {
            now = static_cast<uint8_t>((now & ~0x10) | (~last & 0x10));
        }
        SetRam8(kCtl4 + 1, last);
        SetRam8(kCtl4, now);
        return false;
    }
    // (012BDC, 016942: the training dummies' round and a round's tally begin; without it the fourth went on as the
    // scene before had it walk, off to the left after round 6's)
    bool PlayControlsClearFour(M68K &) { // 00B264, 00B45A, 00B5E8 (after the three's cleared; 00B7A0's: four_rounds.cpp)
        if (g_four) {
            SetRam16(kCtl4, 0);
        }
        return false;
    }
    // 019BA6 runs each player's record but one in state 0206 (019BE2), its controls given it (+A0); 019B7C those in
    // 0206: the fourth's first
    template <bool kIn206> bool RunFour(M68K &c) { // 019BA6, 019B7C
        if (!g_four) {
            return false;
        }
        const bool in206 = Ram16(kFourth + 0x28) == 0x206;
        if (!kIn206) {
            SetRam16(kFourth + 0xA0, Ram16(kCtl4));
        }
        if (in206 == kIn206) {
            CallKeeping(c, 0x019BE2, [&] { c.a[0] = InRegister(kFourth); });
        }
        return false;
    }
    // 019C30 counts the players in play as each is run (A5+1AC): the stage's script (enemies come by it, 00F762), the
    // enemies' strength (003C36, a table of 0-3) and how hard the game is (00B838) take it for one to three. Four
    // count as three.
    bool CountFour(M68K &c) { // 019C30 (addq.b #1,0x1AC(a5))
        if (!g_four || Ram8(kVars + 0x1AC) < 3) {
            return false;
        }
        c.pc = 0x019C34;
        c.cycles += 16;
        return true;
    }
    // 012F78 readies the round's start: each record put where the camera is (012FF6), its state cleared (01301A) and
    // its facing set (013046)
    bool RoundReadyFour(M68K &c) { // 01300E (after the three's put)
        if (g_four) {
            SetRam16(kFourth + 4, static_cast<uint16_t>(c.d[2]));
            SetRam16(kFourth + 8, static_cast<uint16_t>(c.d[3]));
        }
        return false;
    }
    bool RoundStateFour(M68K &) { // 013026 (after the three's cleared)
        if (g_four) {
            SetRam32(kFourth + 0x28, 0);
        }
        return false;
    }
    bool RoundFacingFour(M68K &c) { // 013052 (rts)
        if (g_four) {
            SetRam8(kFourth + 0x32, static_cast<uint8_t>(c.d[0]));
        }
        return false;
    }

    // --- The masks of who plays (A5-3E, -1C59, -1C58) have the fourth's bit 3 as the task's code sets it (bset by the
    // place), and keep it: what looks at them a bit at a time sees the fourth. Where the game takes a mask whole for a
    // table's index (of eight: where the players stand, how hard the game is, a jump by who plays) it is given the
    // three's bits alone, a table of the game's own each; the fourth's own are made where they are needed. With the
    // fourth alone in, the first's: a table's row for nobody is no row (a place in a scene nobody could walk to).
    uint32_t Three(uint32_t mask) {
        return (mask & 0xF) == 8 ? 1 : mask & 7;
    }
    template <int kReg> bool ThreeBits(M68K &c) { // the instruction after the mask's move.b into the register
        if (g_four) {
            c.d[kReg] = (c.d[kReg] & ~0xFu) | Three(c.d[kReg]);
        }
        return false;
    }
    template <int kReg> bool AddThreeBits(M68K &c) { // add.b -0x3E(a5),dN
        if (!g_four) {
            return false;
        }
        SetLow8(c.d[kReg], static_cast<uint8_t>(c.d[kReg] + Three(Ram8(kMaskIn))));
        c.pc += 4;
        c.cycles += 12;
        return true;
    }
    // 00B2D2: the three all taking part (cmpi.b #$7,-0x1C59(a5))
    bool AllThreeFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        c.flagZ = (Ram8(kMaskPart) & 7) == 7;
        c.pc = 0x00B2D8;
        c.cycles += 16;
        return true;
    }
} // namespace

// The cheats (game.cpp's Cheats) for the fourth: its health kept full, its lives at 2
void FourCheats(bool health, bool lives) {
    if (!four::g_four || Ram8(four::kFourth + kInPlay) != 1) {
        return;
    }
    const auto hp = static_cast<int16_t>(Ram16(four::kFourth + kHealth));
    if (health && hp > 0 && hp < kHealthFull) {
        SetRam16(four::kFourth + kHealth, static_cast<uint16_t>(kHealthFull));
    }
    if (lives && Ram8(four::kLives4) < 2) {
        SetRam8(four::kLives4, 2);
    }
}

void SetFourPlayers(bool on) {
    four::g_four = on;
}

void RegisterFour() {
    RegisterFourSelect();
    RegisterFourTables();
    RegisterFourPanel();
    RegisterFourEnemies();
    RegisterFourRounds();
    RegisterFourScenes();
    RegisterFourChecks();
    RegisterFourContest();
    RegisterFourTally();
    RegisterFourVersus();
    RegisterFourTitle();
    RegisterFourCamera();
    RegisterFourBosses();
    RegisterFourEnding();
    RegisterFourLabel();
    AddHook(HookAt(0x0198AA), "PoolClear", PoolClear);
    AddHook(HookAt(0x0199DC), "PoolList", PoolList);
    AddHook(HookAt(0x0270B4), "PoolLookScan", PoolLook<4, 5, 0x0270B6>);
    AddHook(HookAt(0x04E3F4), "PoolLookRun", PoolLook<0, 7, 0x04E3F8>);
    AddHook(HookAt(0x019758), "KeepFour", KeepFour);
    AddHook(HookAt(0x01975C), "KeptFour", KeptFour);
    AddHook(HookAt(0x0197C4), "PlaceFour", PlaceFour);
    AddHook(HookAt(0x0006DC), "ReadFour", ReadFour);
    AddHook(HookAt(0x0012F2), "StartFour", StartFour);
    AddHook(HookAt(0x0072BA), "ChuteFour", ChuteFour);
    AddHook(HookAt(0x0072DA), "ChuteFour", ChuteFour);
    AddHook(HookAt(0x00B8A8), "TaskMadeFour", TaskMadeFour);
    AddHook(HookAt(0x00B916), "TaskFour", TaskFour);
    AddHook(HookAt(0x002156), "StartRecordsFour", StartRecordsFour);
    // (each: the place after a mask's move.b into a register, used as an index)
    AddHook(HookAt(0x0038A2), "ThreeBits", ThreeBits<1>);
    AddHook(HookAt(0x00AE28), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x00B828), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x00D93A), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x00D986), "ThreeBits", ThreeBits<5>);
    AddHook(HookAt(0x00DA1C), "ThreeBits", ThreeBits<0>);
    // (00DA5A, 00DD18: four_bosses.cpp)
    AddHook(HookAt(0x00E1B4), "ThreeBits", ThreeBits<1>);
    AddHook(HookAt(0x012874), "ThreeBits", ThreeBits<0>);
    // (012BE0: four_versus.cpp, StartFour)
    AddHook(HookAt(0x01428C), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x0143EA), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x0145F6), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x01474C), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x01490C), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x014A8C), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x014B1E), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x0152A6), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x01532E), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x015BA0), "ThreeBits", ThreeBits<0>);
    AddHook(HookAt(0x015D6E), "ThreeBits", ThreeBits<0>);
    // (016182: a scene's walkers still on their way, a bit each, the fourth's too: four_scenes.cpp)
    // (016BAA: four_tally.cpp, ColumnsFour)
    AddHook(HookAt(0x021DEC), "ThreeBits", ThreeBits<6>);
    AddHook(HookAt(0x04B082), "ThreeBits", ThreeBits<1>);
    AddHook(HookAt(0x015222), "AddThreeBits", AddThreeBits<1>);
    AddHook(HookAt(0x01584C), "AddThreeBits", AddThreeBits<1>);
    AddHook(HookAt(0x019C86), "AddThreeBits", AddThreeBits<0>);
    AddHook(HookAt(0x00B2D2), "AllThreeFour", AllThreeFour);
    AddHook(HookAt(0x01279E), "RoundStartFour", RoundStartFour);
    AddHook(HookAt(0x001D76), "CarriedFour", CarriedFour);
    AddHook(HookAt(0x001DCC), "PanelFour", PanelFour);
    AddHook(HookAt(0x00AFF8), "CarryFour", CarryFour);
    AddHook(HookAt(0x01752A), "CarryAllFour", CarryAllFour);
    AddHook(HookAt(0x00B212), "ReadyFour", ReadyFour);
    AddHook(HookAt(0x00B2DE), "StandFour", StandFour);
    AddHook(HookAt(0x010414), "PlayControlsFour", PlayControlsFour);
    AddHook(HookAt(0x010428), "PlayControlsFour", PlayControlsFour);
    AddHook(HookAt(0x00B264), "PlayControlsClearFour", PlayControlsClearFour);
    AddHook(HookAt(0x00B45A), "PlayControlsClearFour", PlayControlsClearFour);
    AddHook(HookAt(0x012BDC), "PlayControlsClearFour", PlayControlsClearFour);
    AddHook(HookAt(0x016942), "PlayControlsClearFour", PlayControlsClearFour);
    AddHook(HookAt(0x00B5E8), "PlayControlsClearFour", PlayControlsClearFour);
    AddHook(HookAt(0x019BA6), "RunFour", RunFour<false>);
    AddHook(HookAt(0x019B7C), "RunFour", RunFour<true>);
    AddHook(HookAt(0x019C30), "CountFour", CountFour);
    AddHook(HookAt(0x01300E), "RoundReadyFour", RoundReadyFour);
    AddHook(HookAt(0x013026), "RoundStateFour", RoundStateFour);
    AddHook(HookAt(0x013052), "RoundFacingFour", RoundFacingFour);
}

} // namespace cps2recomp
