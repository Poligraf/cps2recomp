// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the fourth in the ending's runs of each player, and a few more of the
// game's things done for each of the three.
//
// - 00D632 shows each player taking part in turn (D7 the place, A0 its record, A5-7F3F the bits of those left): its
//   "1PLAYER" to "3PLAYER" coming in (00D6F2: big letters from a table of three, 00D59A), its character, then waits
//   while any of the three's tasks is at 0A (00D816); after the third (00D8A0: D7 3) it goes on. The fourth's after
//   the third's, its words "4PLAYER" (the big 4 after the 3, D186).
// - 05BB20 writes the names of the characters in the game one after the other (05BAEE's table, from 90A5A0): the
//   fourth's after them.
// - 054878 has each in the game shout in turn (the bits at its +32, a state each: 0548EA, 05490A, 05492A; the
//   character's 41 on), then 05494A's: the fourth's before it.
// - 014F54 picks two characters nobody plays for a scene (bits of those taken in D6, a free one at random for D0,
//   another for D1): the fourth's taken too; with four taken, one is left, and both are it.
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    constexpr uint32_t kLeft = kVars - 0x7F3F; // (00D632's bits of those not yet shown)

    // --- 00D632: after the third, the fourth if it took part (its bit still in A5-7F3F)
    bool EndingNextFour(M68K &c) { // 00D8B0 (the three done: D7 3)
        if (!g_four || (c.d[7] & 0xFFFF) != 3 || !(Ram8(kLeft) & 8)) {
            return false;
        }
        c.a[0] = InRegister(kFourth);
        c.pc = 0x00D68C;
        c.cycles += 20;
        return true;
    }
    bool EndingFourthDoneFour(M68K &c) { // 00D89A (movea.w (a7)+,a0; move.w (a7)+,d7: the fourth's, D7 3)
        if (!g_four || Ram16(c.a[7] + 2) != 3) {
            return false;
        }
        c.a[0] = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(Ram16(c.a[7]))));
        SetLow16(c.d[7], 3);
        c.a[7] += 4;
        c.pc = 0x00D8B0; // (and on, its bit cleared)
        c.cycles += 30;
        return true;
    }
    // Its words, each frame of their coming in (00D6F2: A0 popped, D6 pushed, D4 its frame times 0x100 up from
    // 90A920, 000C36 with colour 1E; then its character's name, 00D71E)
    bool EndingWordsFour(M68K &c) { // 00D6F2
        if (!g_four || (c.d[7] & 0xFFFF) != 3) {
            return false;
        }
        c.a[0] = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(Ram16(c.a[7]))));
        SetRam16(c.a[7], static_cast<uint16_t>(c.d[6]));
        const auto d4 = static_cast<uint16_t>(c.d[6] << 8);
        SetLow16(c.d[4], d4);
        uint32_t at = 0x90A920 - static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(d4)));
        static const uint16_t kWords[] = {0xD186, 0xD42E, 0xD426, 0xD400, 0xD460, 0xD408, 0xD442}; // (4PLAYER)
        for (const uint16_t code : kWords) {
            c.Write(at, 1, code);
            c.Write(at + 2, 1, 0x1E);
            c.Write(at + 4, 1, static_cast<uint16_t>(code + 0x10));
            c.Write(at + 6, 1, 0x1E);
            c.Write(at + 0x80, 1, static_cast<uint16_t>(code + 1));
            c.Write(at + 0x82, 1, 0x1E);
            c.Write(at + 0x84, 1, static_cast<uint16_t>(code + 0x11));
            c.Write(at + 0x86, 1, 0x1E);
            at += 0x100;
        }
        c.a[2] = at;
        c.d[5] = 0x1E;
        c.pc = 0x00D71E;
        c.cycles += 600;
        return true;
    }
    // The wait while a task is at 0A (00D816, none left to show): the fourth's task too
    bool EndingWaitFour(M68K &c) { // 00D838
        if (g_four && Ram8(kLeft) == 0 && Ram8(kTask4 + kTaskState) == 0x0A) {
            c.pc = 0x00D816;
            c.cycles += 20;
            return true;
        }
        return false;
    }

    // --- 05BB20's names (A3 where the next goes, D6 -1 and A2 past the third's when they are done)
    bool EndingNamesFour(M68K &c) { // 05BB6C (jmp $1510)
        if (!g_four || !Is(c.a[2], kPastThird) || (c.d[6] & 0xFFFF) != 0xFFFF || !(Ram8(kMaskIn) & 8)) {
            return false;
        }
        const uint32_t table = 0x05BAEE;
        const uint32_t character = Ram16(kFourth + 0x20);
        uint32_t name = table + static_cast<uint32_t>(static_cast<int16_t>(c.Read(table + 2 * character, 1)));
        uint32_t at = c.a[3];
        for (int n = 0; n < 12; n++, name++) {
            const auto ch = static_cast<uint8_t>(c.Read(name, 0));
            if (ch & 0x80) {
                break;
            }
            c.Write(at, 1, static_cast<uint16_t>(0xD000 | ch));
            c.Write(at + 2, 1, 0x0A);
            at += kTextColumn;
        }
        c.a[3] = at;
        return false;
    }

    // --- 054878's shouts: the fourth's (its bit at +32) before 05494A's, with as long a wait (+1F 0x64) after it
    bool ShoutFour(M68K &c) { // 05494A
        const uint32_t o = c.a[0];
        if (!g_four || !(Ram8(o + 0x32) & 8)) {
            return false;
        }
        SetRam8(o + 0x32, static_cast<uint8_t>(Ram8(o + 0x32) & ~8));
        SetRam8(o + 0x1F, 0x64);
        SetLow16(c.d[0], static_cast<uint16_t>(Ram16(kFourth + 0x20) + 0x41));
        c.pc = 0x006598; // (jmp, as the others')
        c.cycles += 40;
        return true;
    }

    // --- 014F54's two characters nobody plays
    bool ExtrasTakenFour(M68K &c) { // 014F82 (jsr $F98: the three's taken)
        if (FourthIn()) {
            c.d[6] |= 1u << (Ram16(kFourth + 0x20) & 7);
        }
        return false;
    }
    bool SecondExtraFour(M68K &c) { // 014F92 (D0 the first; none left for the second)
        if (!g_four || (c.d[6] & 0xFF) != 0xFF) {
            return false;
        }
        SetLow16(c.d[1], static_cast<uint16_t>(c.d[0]));
        c.pc = 0x014FA0; // (rts)
        c.cycles += 20;
        return true;
    }
} // namespace

void RegisterFourEnding() {
    AddHook(HookAt(0x00D8B0), "EndingNextFour", EndingNextFour);
    AddHook(HookAt(0x00D89A), "EndingFourthDoneFour", EndingFourthDoneFour);
    AddHook(HookAt(0x00D6F2), "EndingWordsFour", EndingWordsFour);
    AddHook(HookAt(0x00D838), "EndingWaitFour", EndingWaitFour);
    AddHook(HookAt(0x05BB6C), "EndingNamesFour", EndingNamesFour);
    AddHook(HookAt(0x05494A), "ShoutFour", ShoutFour);
    AddHook(HookAt(0x014F82), "ExtrasTakenFour", ExtrasTakenFour);
    AddHook(HookAt(0x014F92), "SecondExtraFour", SecondExtraFour);
}

} // namespace cps2recomp
