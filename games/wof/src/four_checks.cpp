// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the game's questions about the players, asked of the fourth too.
//
// Here and there the game asks each of the three by name (its record's address): the least health of those in the
// game, whether any still stands, which has done the most, whether one plays a character, and drains their health
// when the time is up. Each is asked of the fourth after the third.
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    int16_t Health4() {
        return static_cast<int16_t>(Ram16(kFourth + 0x82));
    }

    // 00F70A: the least health (D0) of those in a mask (D6)
    bool LeastHealthFour(M68K &c) { // 00F738 (after the third's)
        if (g_four && (c.d[6] & 8) && Health4() < static_cast<int16_t>(c.d[0])) {
            SetLow16(c.d[0], static_cast<uint16_t>(Health4()));
        }
        return false;
    }
    // 016B56: the same, in D2 of those in D1
    bool LeastHealthTooFour(M68K &c) { // 016B66 (after the third's)
        if (g_four && (c.d[1] & 8) && Health4() < static_cast<int16_t>(c.d[2])) {
            SetLow16(c.d[2], static_cast<uint16_t>(Health4()));
        }
        return false;
    }
    // 00FA32: how many in the game have their +8C (D0)
    bool CountedFour(M68K &c) { // 00FA62 (after the third's)
        if (FourthIn() && Ram16(kFourth + 0x8C) != 0) {
            SetLow16(c.d[0], static_cast<uint16_t>(c.d[0] + 1));
        }
        return false;
    }
    // 0102CE: whether any in the game has health left (0102FC on), else D0 0
    // (0102FC comes back here, the answer 0, while either of A5+1AE and +1AD is set: not sent there again)
    bool AnyStandsFour(M68K &c) { // 0102F8 (moveq #0,d0: none of the three)
        if (!FourthIn() || Health4() < 0 || Ram8(kVars + 0x1AE) != 0 || Ram8(kVars + 0x1AD) != 0) {
            return false;
        }
        c.pc = 0x0102FC;
        c.cycles += 10;
        return true;
    }
    // 016FD8: the one in the game who has done the most (+AA; A0 its record, D0 how much: the later on a tie)
    bool MostFour(M68K &c) { // 01701A (tst.w d0)
        if (FourthIn() && !(static_cast<uint16_t>(c.d[0]) > Ram16(kFourth + 0xAA))) {
            c.a[0] = InRegister(kFourth);
            SetLow16(c.d[0], Ram16(kFourth + 0xAA));
        }
        return false;
    }
    // 017BA2: one whose +63 is set (A0 its record, 017BC8 on), else rts
    bool MarkedFour(M68K &c) { // 017BC6 (rts: none of the three)
        if (!FourthIn() || Ram8(kFourth + 0x63) == 0) {
            return false;
        }
        c.a[0] = InRegister(kFourth);
        c.pc = 0x017BC8;
        c.cycles += 12;
        return true;
    }
    // 034C26 and 046052: whether a player plays a character (Abaka, Kadan), for what an enemy says
    template <uint16_t kChar, uint32_t kFound> bool PlaysFour(M68K &c) { // (the last test's branch)
        if (!g_four || Ram8(kFourth) == 0 || Ram16(kFourth + 0x20) != kChar) {
            return false;
        }
        c.pc = kFound;
        c.cycles += 10;
        return true;
    }
    // 04D4A8: each in play's x given to 04D4E0 (whether one has passed the object's +A0)
    bool PassedFour(M68K &c) { // 04D4DE (rts, after the third's)
        if (g_four && Ram8(kFourth) != 0) {
            CallKeeping(c, 0x04D4E0, [&] { SetLow16(c.d[1], Ram16(kFourth + 4)); });
        }
        return false;
    }
    // 05C56C: the characters of those started, a bit each, in (A2)
    bool CharactersFour(M68K &c) { // 05C588 (after the third's)
        if (g_four && (Ram8(kMaskStarted) & 8)) {
            SetRam8(c.a[2], static_cast<uint8_t>(Ram8(c.a[2]) | (1 << (Ram16(kFourth + 0x20) & 7))));
        }
        return false;
    }
    // 012464: the time up, each in the game loses a point of health every 48 frames; one at 0 is marked (A5+200, a
    // bit by place), and when all are the round is lost (0124C4, against A5-3E)
    bool TimeUpFour(M68K &c) { // 0124A8 (the third's turn)
        if (!FourthIn()) {
            return false;
        }
        const int16_t hp = Health4();
        if (hp < 0) {
            c.pc = 0x0124F2;
            c.cycles += 20;
            return true;
        }
        if (hp == 0) {
            SetRam8(kVars + 0x200, static_cast<uint8_t>(Ram8(kVars + 0x200) | 8));
        } else {
            SetRam16(kFourth + 0x82, static_cast<uint16_t>(hp - 1));
        }
        return false;
    }
    // --- The ending's figures. 05BB88 puts each player's figure where a table by those taking part says (05BBE4: 8
    // words, by A5-1C59 whole): with the fourth's bit in it the table is read past its end, so it is given the three's
    // bits (the fourth has no figure of its own there). The rest as the game does it.
    bool EndingFigureFour(M68K &c) { // 05BB88
        if (!g_four) {
            return false;
        }
        const uint32_t o = c.a[0];
        SetRam8(o + 0x28, static_cast<uint8_t>(Ram8(o + 0x28) + 2));
        SetRam8(o + 0x1F, 0x6E);
        const uint32_t place = Ram8(o + 0x23), part = Ram8(kMaskPart);
        SetLow8(c.d[0], static_cast<uint8_t>(place));
        if (place > 7 || !(part & (1u << place))) {
            c.pc = 0x05BD86;
            c.cycles += 60;
            return true;
        }
        if (place == 3) { // (the fourth's: at the end of the three's line, one more of its steps)
            SetRam16(o + 4, static_cast<uint16_t>(-0x20));
            SetRam16(o + 8, 0x60);
        } else {
            const uint32_t three = part & 7;
            const uint32_t at = 0x05BBE6 + (c.Read(0x05BBE4 + 2 * three, 1) & 0xFFFF) + 4 * place;
            SetRam16(o + 4, static_cast<uint16_t>(c.Read(at, 1)));
            SetRam16(o + 8, static_cast<uint16_t>(c.Read(at + 2, 1)));
        }
        const uint32_t record = kVars + 0x3E1C + Ram16(o + 0x26);
        const uint16_t character = Ram16(record + 0x20);
        SetRam16(o + 0x22, character);
        const uint32_t entry = 0x05BC18 + 12 * static_cast<uint32_t>(static_cast<int16_t>(character));
        c.a[1] = entry + 8;
        c.a[4] = c.Read(entry, 2);
        SetRam32(o + 0x50, c.Read(entry + 4, 2));
        SetRam32(o + 0x54, c.Read(entry + 8, 2));
        c.d[1] = static_cast<uint32_t>(static_cast<int16_t>(character) * 12); // (muls)
        SetLow16(c.d[0], static_cast<uint16_t>(4 * place));
        Bsr(c, 0x00252C);
        c.pc = 0x05BBE0;
        c.cycles += 200;
        return true;
    }
    // The throne room's script (05D024, run by 05C922: each entry a word to wait for, then the object's +20, x, y, +22,
    // +24, +26) has the three's figures (+20 2, the place, it times 4, the record's offset from the first's): the
    // fourth's after them, its record's offset the fourth's (0x3220)
    bool FourthFigureFour(M68K &c) { // 05C956 (A6 past the entry)
        if (!g_four || !Is(c.a[6], 0x05D04E) || !(Ram8(kMaskPart) & 8)) {
            return false;
        }
        const Kept kept(c);
        Bsr(c, 0x001426); // (a free object, A1; carry set when none)
        if (!c.flagC) {
            const uint32_t o = c.a[1];
            SetRam16(o, 0x101);
            SetRam16(o + 0x20, 2);
            SetRam16(o + 4, 0);
            SetRam16(o + 8, 0);
            SetRam16(o + 0x22, 3);
            SetRam16(o + 0x24, 0x0C);
            SetRam16(o + 0x26, static_cast<uint16_t>(kFourth - (kVars + 0x3E1C)));
        }
        kept.Put(c);
        return false;
    }
    // 05C588's five heroes: the three's characters where they started (05C624), then the first not taken (05C64A, the
    // fourth and fifth): the fourth's its character where it started
    bool FourthHeroFour(M68K &c) { // 05C64A (D2 the figure: 3 or 4)
        if (!g_four || !(Ram8(kMaskStarted) & 8) || (c.d[2] & 0xFFFF) != 3) {
            return false;
        }
        SetLow16(c.d[2], Ram16(kFourth + 0x20));
        Return(c);
        c.cycles += 40;
        return true;
    }
} // namespace

void RegisterFourChecks() {
    AddHook(HookAt(0x00F738), "LeastHealthFour", LeastHealthFour);
    AddHook(HookAt(0x016B66), "LeastHealthTooFour", LeastHealthTooFour);
    AddHook(HookAt(0x00FA62), "CountedFour", CountedFour);
    AddHook(HookAt(0x0102F8), "AnyStandsFour", AnyStandsFour);
    AddHook(HookAt(0x01701A), "MostFour", MostFour);
    AddHook(HookAt(0x017BC6), "MarkedFour", MarkedFour);
    AddHook(HookAt(0x034C3C), "PlaysFour", PlaysFour<4, 0x034C3E>);
    AddHook(HookAt(0x046068), "PlaysFour", PlaysFour<3, 0x04606A>);
    AddHook(HookAt(0x04D4DE), "PassedFour", PassedFour);
    AddHook(HookAt(0x05C588), "CharactersFour", CharactersFour);
    AddHook(HookAt(0x05BB88), "EndingFigureFour", EndingFigureFour);
    AddHook(HookAt(0x05C956), "FourthFigureFour", FourthFigureFour);
    AddHook(HookAt(0x05C64A), "FourthHeroFour", FourthHeroFour);
    AddHook(HookAt(0x0124A8), "TimeUpFour", TimeUpFour);
}

} // namespace cps2recomp
