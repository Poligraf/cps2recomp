// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons' fourth player (four.cpp): the stages' own scenes, which go through the three players by name.
//
// - A floor that gives way (the object at 026306 on): 026A6A asks 02755E of each player (a1) for one it catches, 02722E
//   waits for each to be ready (02752E) before the scene goes on, and 027366's end (0273CE-02743A) lowers each standing
//   one (+04 2: its height +0C a pixel a frame, to 40, its fall's speed +18 cleared). Then 052FCE makes the object that
//   moves them to the floor below (053010): when each in the game stands still (+04 from 200 to 20C) it marks them in its
//   +60 (bits 0-2) and puts each at its place from a table of three (053286, by its +36: across and in depth), a step
//   apart along a diagonal, its state made standing (053268).
// The fourth is asked, waited for, lowered, marked (bit 3) and put a step on from the third.
//
// - Power-ups (064C82, a stage's chest's among them): for each player in the game whose weapon's or armour's level
//   (+49, +4A by D3) is D4 at most, counted (D5) and then made (064CD8 on, by record, the loop's count D6 2-0 the
//   item's +64, the count its +63, its player's number and character); an item flies out at a speed from a table by the
//   count and that slot (064DC8, a row of four for one to three items). A chest keeps its items in a list of three
//   (+62, by the slot) and waits while any is there (053FAE).
// The fourth is counted (the count marked +10, which the table's row leaves alone), its item made by the loop's body
// run once more (slot 3), the items of a drop with the fourth flying out in four lanes, and a chest waits for its item
// too (kept in the fourth's own RAM).
//
// - The ending: 06A01E sets each player for it (06A282), 069C6E makes each ready (069C82, by name), and 069A40 places those in the game (069CB4: D7
//   the count less one, the records walked from the first, those in the game placed from a layout for that count, by
//   the slot D6 counting down, 069D18: one to three; each its character's pose, 069D3C). The fourth is made ready
//   after the third; with four in the game (the count kept to three, four_counts.cpp) the four are placed as the game's
//   three are, the fourth at the front on the right.
//
// - A Cleric's healing past its full (0645E4: D0 what is left over) goes to the other two by place (06463C each, those in
//   play and not Clerics). With four, to the other three.
//
// - Enemies, traps and the like asking whether a player is there (each its own routine, A1 the player), by name:
//   those that stop at the first found ask the fourth when the third is not (02E4F8, 031580, 032340, 036D7C, 039EB2,
//   039EF0), or before the third where the third's is the last word (0293B6, 03A516, 03F3A6, 03F422); those that look at
//   each look at the fourth too (036CE8 the best of them, 039966 and 042374 a trap's touch, 0600BC near enough, 035706
//   the one with the most health). A moving floor carries each standing player (0232D4), and the earthquake shakes
//   each (0561B2): the fourth too.
#include "four.h"
#include "hook_calls.h"

namespace cps2recomp {

namespace {
    using namespace kod;
    using namespace kod::four;

    bool CatchFour(M68K &c) { // 026A9A: beq (none of the three caught)
        if (!InPlay4() || !c.flagZ) {
            return false;
        }
        c.a[1] = kFourth;
        Bsr(c, 0x02755E);
        return false; // (the beq goes by the fourth's answer)
    }

    bool ReadyFour(M68K &c) { // 02728E: the three ready
        if (!InPlay4()) {
            return false;
        }
        c.a[1] = kFourth;
        Bsr(c, 0x02752E);
        if (!c.flagZ) {
            c.pc = 0x0272FA;
            return true;
        }
        return false;
    }

    bool LowerFour(M68K &) { // 02743A: rts, the three lowered
        if (InPlay4() && Ram8(kFourth + 0x04) == 2 && static_cast<int16_t>(Ram16(kFourth + 0x0C)) < 0x40) {
            SetRam16(kFourth + 0x18, 0);
            SetRam16(kFourth + 0x0C, static_cast<uint16_t>(Ram16(kFourth + 0x0C) + 1));
        }
        return false;
    }

    bool StillFour(M68K &c) { // 0530A0: the three in the game standing still, marked
        if (!InPlay4()) {
            return false;
        }
        const uint16_t state = Ram16(kFourth + 0x04);
        if (state < 0x200 || state >= 0x20C) {
            c.pc = 0x0530EA; // (not yet)
            return true;
        }
        SetRam8(c.a[0] + 0x60, static_cast<uint8_t>(Ram8(c.a[0] + 0x60) | 8));
        return false;
    }

    bool PlaceFour(M68K &c) { // 05315C: the three put at their places (A1 the table's entry)
        if (!g_four || (Ram8(c.a[0] + 0x60) & 8) == 0) {
            return false;
        }
        const uint32_t places = c.a[1];
        const auto at = [&](int n) { return static_cast<int16_t>(c.Read(places + static_cast<uint32_t>(n) * 2, 1)); };
        SetRam16(kFourth + kX, static_cast<uint16_t>(at(4) + (at(4) - at(2))));
        SetRam16(kFourth + 0x10, static_cast<uint16_t>(at(5) + (at(5) - at(3))));
        const uint32_t a2 = c.a[2];
        c.a[2] = kFourth;
        Bsr(c, 0x053268);
        c.a[2] = a2;
        return false;
    }

    constexpr uint32_t kItemPass = kOwn + 0x18C; // (byte: the loop's body is being run for the fourth)
    constexpr uint32_t kItem4 = kOwn + 0x190;    // (long: the fourth's item from a chest)
    constexpr uint32_t kItemChest = kOwn + 0x194; // (long: that chest)
    bool ItemFor4(M68K &c) {
        const uint32_t level = kFourth + 0x49 + (c.d[3] & 1);
        return InPlay4() && static_cast<int8_t>(c.d[4] & 0xFF) >= static_cast<int8_t>(Ram8(level));
    }
    bool ItemsCountFour(M68K &c) { // 064CAA: tst.b d5, the three counted
        if (ItemFor4(c)) {
            SetByte(c, 5, static_cast<uint8_t>(((c.d[5] & 0x0F) + 1) | 0x10));
        }
        return false;
    }
    bool ItemsBeginFour(M68K &) { // 064CD8: the items made
        SetRam8(kItemPass, 0);
        return false;
    }
    bool ItemsMoreFour(M68K &c) { // 064D52: dbra d6, the next record
        if (Ram8(kItemPass) != 0) { // (the fourth's made: the end)
            SetRam8(kItemPass, 0);
            if (Ram32(kItemChest) == (c.a[0] & 0xFFFFFF)) {
                SetRam32(kItem4, c.a[1] & 0xFFFFFF);
            }
            c.pc = 0x064D56;
            return true;
        }
        if ((c.d[6] & 0xFFFF) != 0 || (c.d[5] & 0x10) == 0 || !ItemFor4(c)) {
            return false;
        }
        SetRam8(kItemPass, 1);
        const bool chest = Ram16(c.a[0] + 0x02) == 0x20 && Ram8(c.a[0] + 0x36) == 9;
        SetRam32(kItemChest, chest ? c.a[0] & 0xFFFFFF : 0);
        SetRam32(kItem4, 0);
        c.a[2] = kFourth;
        c.d[6] = (c.d[6] & 0xFFFF0000) | 3;
        c.pc = 0x064CE0;
        return true;
    }
    bool ItemSpeedFour(M68K &c) { // 064DCE: its speed set from the table
        if ((Ram8(c.a[0] + 0x63) & 0x10) != 0) {
            // (by the slot: the third's 0, the second's 1, the first's 2, the fourth's 3; the first leftmost, as the
            // table has the three)
            static constexpr int16_t kSpread[4] = {0x80, -0x80, -0x180, 0x180};
            SetRam16(c.a[0] + 0x14, static_cast<uint16_t>(kSpread[Ram8(c.a[0] + 0x64) & 3]));
        }
        return false;
    }
    bool ChestWaitFour(M68K &c) { // 053FDC: tst.b d1, the chest's items still there counted
        if (g_four && Ram32(kItemChest) == (c.a[0] & 0xFFFFFF)) {
            const uint32_t item = Ram32(kItem4);
            if (item != 0 && Ram8(item) != 0 && Ram16(item + 0x02) == 8) {
                SetByte(c, 1, static_cast<uint8_t>(c.d[1] + 1));
            }
        }
        return false;
    }

    bool EndSetFour(M68K &c) { // 06A036: each player set for the ending (06A282, by name)
        if (g_four) {
            const uint32_t a1 = c.a[1];
            c.a[1] = kFourth;
            Bsr(c, 0x06A282);
            c.a[1] = a1;
        }
        return false;
    }
    bool EndReadyFour(M68K &c) { // 069CB2: rts, a player made ready for the ending (the third's the last)
        if (g_four && (c.a[1] & 0xFFFFFF) == Player(2)) {
            const uint32_t a1 = c.a[1];
            c.a[1] = kFourth;
            Bsr(c, 0x069C82);
            c.a[1] = a1;
        }
        return false;
    }
    bool EndPlacesFour(M68K &c) { // 069A54: bsr 069CB4, D7 the count less one
        if (!g_four) {
            return false;
        }
        int in = 0;
        for (int p = 0; p < 4; p++) {
            in += Ram8(Player(p) + kInPlay) != 0;
        }
        if (in < 4) {
            return false;
        }
        // (each player's, across and in depth from the camera: the first, second and third where the game's layout of
        // three has them, the fourth at the front on the right)
        static constexpr int16_t kPlaces[4][2] = {{256, 96}, {224, 64}, {292, 72}, {300, 100}};
        for (int p = 0; p < 4; p++) {
            const uint32_t record = Player(p);
            const int16_t *place = kPlaces[p];
            SetRam8(record + 0x61, 0);
            SetRam16(record + kX, static_cast<uint16_t>(Ram16(0xFF8000 - 0x6EC2) + place[0]));
            SetRam16(record + 0x10, static_cast<uint16_t>(Ram16(0xFF8000 - 0x6EBE) + place[1]));
            SetRam8(record + 0x35, 0);
            const uint32_t pose = c.Read(0x069D3C + (Ram8(record + kCharacter) & 7) * 4, 2);
            CallKeeping(c, 0x0015B6, [&] {
                c.a[0] = record;
                c.a[4] = pose;
                c.d[0] = 0;
            });
        }
        c.pc = 0x069A58;
        return true;
    }

    bool HealOthersFour(M68K &c) { // 0645FE: a Cleric (A1) has healing left over (D0)
        if (!g_four) {
            return false;
        }
        const uint8_t self = Ram8(c.a[1] + kNumber);
        for (int n = 0; n < 4; n++) {
            if (n != self) {
                c.a[1] = Player(n);
                Bsr(c, 0x06463C);
            }
        }
        Return(c);
        return true;
    }

    // (a player's own routine asked for the fourth, A1 put back; the flags as it leaves them)
    void AskFour(M68K &c, uint32_t routine) {
        const uint32_t a1 = c.a[1];
        c.a[1] = kFourth;
        Bsr(c, routine);
        if (c.flagZ) {
            c.a[1] = a1;
        }
    }
    // Found when the answer is not 0: the branch after the third's goes by the fourth's when the third's is 0
    struct Ask {
        uint32_t at, routine;
    };
    constexpr Ask kAskAfter[] = {
        {HookAt(0x02E4F8), 0x02E96E}, {HookAt(0x032340), 0x0324E2}, {HookAt(0x036D7C), 0x036E18},
        {HookAt(0x039EB2), 0x03A4B0}, {HookAt(0x039EF0), 0x03A4B0},
    };
    bool AskAfterFour(M68K &c) {
        if (!InPlay4() || !c.flagZ) {
            return false;
        }
        for (const Ask &ask : kAskAfter) {
            if (ask.at == c.pc) {
                AskFour(c, ask.routine);
            }
        }
        return false;
    }
    bool AskFoundZeroFour(M68K &c) { // 031580: beq, found when 0 (031586)
        if (InPlay4() && !c.flagZ) {
            AskFour(c, 0x03170C);
        }
        return false;
    }
    // Before the third's, which is the last (its routine falls in or is jumped to): found (not 0) goes where the
    // others' found go
    struct AskBefore {
        uint32_t at, routine, found;
    };
    constexpr AskBefore kAskBefore[] = {
        {HookAt(0x0293B6), 0x0293C0, 0}, {HookAt(0x03A516), 0x03A51A, 0x03A5B8},
        {HookAt(0x03F3A6), 0x03F3AA, 0x03F406}, {HookAt(0x03F422), 0x03F426, 0x03F480},
    };
    bool AskBeforeFour(M68K &c) {
        if (!InPlay4()) {
            return false;
        }
        for (const AskBefore &ask : kAskBefore) {
            if (ask.at != c.pc) {
                continue;
            }
            AskFour(c, ask.routine);
            if (!c.flagZ) {
                if (ask.found == 0) {
                    Return(c); // (the others' found: rts)
                } else {
                    c.pc = ask.found;
                }
                return true;
            }
        }
        return false;
    }
    bool BestFour(M68K &c) { // 036CE8: tst.l d4, the three looked at (036CF4 each)
        if (InPlay4()) {
            const uint32_t a1 = c.a[1];
            c.a[1] = kFourth;
            Bsr(c, 0x036CF4);
            c.a[1] = a1;
        }
        return false;
    }
    bool TouchFour(M68K &c) { // 039966, 042374: movea.l #FF145A,a1, the third's touch next
        if (InPlay4()) {
            c.a[1] = kFourth;
            Bsr(c, c.pc == 0x039966 ? 0x03996C : 0x04237A);
        }
        return false;
    }
    bool NearFour(M68K &c) { // 0600BC: the three's places looked at (06016E: D0 across, D1 in depth)
        if (InPlay4()) {
            c.d[0] = (c.d[0] & 0xFFFF0000) | Ram16(kFourth + kX);
            c.d[1] = (c.d[1] & 0xFFFF0000) | Ram16(kFourth + 0x10);
            Bsr(c, 0x06016E);
        }
        return false;
    }
    bool HealthiestFour(M68K &c) { // 035706: rts, A1 the one with the most health (+40), D0 its health
        if (InPlay4() && static_cast<int16_t>(Ram16(kFourth + 0x40)) > static_cast<int16_t>(c.d[0] & 0xFFFF)) {
            c.d[0] = (c.d[0] & 0xFFFF0000) | Ram16(kFourth + 0x40);
            c.a[1] = kFourth;
        }
        return false;
    }
    bool CarriedFour(M68K &c) { // 0232FE: each standing player carried across by D0 (a long)
        if (InPlay4() && Ram8(kFourth + 0x04) == 2) {
            SetRam32(kFourth + kX, Ram32(kFourth + kX) + c.d[0]);
        }
        return false;
    }
    bool ShakenFour(M68K &) { // 0561C2: the third's shake next (each standing player 2 up in depth)
        if (InPlay4() && Ram8(kFourth + 0x04) == 2) {
            SetRam16(kFourth + 0x10, static_cast<uint16_t>(Ram16(kFourth + 0x10) - 2));
        }
        return false;
    }
} // namespace

namespace kod::four {
void RegisterStages() {
    for (const Ask &ask : kAskAfter) {
        AddHook(ask.at, "AskAfterFour", AskAfterFour);
    }
    AddHook(0x031580, "AskFoundZeroFour", AskFoundZeroFour);
    for (const AskBefore &ask : kAskBefore) {
        AddHook(ask.at, "AskBeforeFour", AskBeforeFour);
    }
    AddHook(0x036CE8, "BestFour", BestFour);
    AddHook(0x039966, "TouchFour", TouchFour);
    AddHook(0x042374, "TouchFour", TouchFour);
    AddHook(0x0600BC, "NearFour", NearFour);
    AddHook(0x035706, "HealthiestFour", HealthiestFour);
    AddHook(0x0232FE, "CarriedFour", CarriedFour);
    AddHook(0x0561C2, "ShakenFour", ShakenFour);
    AddHook(0x0645FE, "HealOthersFour", HealOthersFour);
    AddHook(0x069CB2, "EndReadyFour", EndReadyFour);
    AddHook(0x06A036, "EndSetFour", EndSetFour);
    AddHook(0x069A54, "EndPlacesFour", EndPlacesFour);
    AddHook(0x064CAA, "ItemsCountFour", ItemsCountFour);
    AddHook(0x064CD8, "ItemsBeginFour", ItemsBeginFour);
    AddHook(0x064D52, "ItemsMoreFour", ItemsMoreFour);
    AddHook(0x064DCE, "ItemSpeedFour", ItemSpeedFour);
    AddHook(0x053FDC, "ChestWaitFour", ChestWaitFour);
    AddHook(0x026A9A, "CatchFour", CatchFour);
    AddHook(0x02728E, "ReadyFour", ReadyFour);
    AddHook(0x02743A, "LowerFour", LowerFour);
    AddHook(0x0530A0, "StillFour", StillFour);
    AddHook(0x05315C, "PlaceFour", PlaceFour);
}
} // namespace kod::four

} // namespace cps2recomp
