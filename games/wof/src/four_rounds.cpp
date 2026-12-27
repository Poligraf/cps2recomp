// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the round's end, and joining or playing on during a game.
//
// At a round's end the game stops each player (00B068), clears the controls and waits for every one in play to stand
// (00AFA0); its steps after (the table at 00B286, A5-1CDC) go through the three from the third down (00B484 and on:
// D7 the place). A player joining or playing on during a game chooses a character in its panel (its task, 00C020 on):
// its controls by its place (00C728: the fourth's would be the third's), a character no other has (00C77A: the two
// others by a table of three); its panel by its place: four_panel.cpp. The game
// asks whether any player taking part holds or presses a button (00215A, 002186) of the three by name.
//
// The round's tally is four_tally.cpp's, the ending's (00D934) four_bosses.cpp's.
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    uint8_t Pressed4() {
        const uint32_t in = Ram32(kIn4);
        return static_cast<uint8_t>((in >> 24) & ~(in >> 16));
    }

    // --- The round's end: each player stopped, the controls cleared, then each one in play waited for
    bool StopFour(M68K &c) { // 00AF78 (after the three's: bsr $B068)
        if (g_four) {
            CallKeeping(c, 0x00B068, [&] { c.a[0] = InRegister(kFourth); });
        }
        return false;
    }
    bool ControlsClearedFour(M68K &) { // 00AF9A (after the three's)
        if (g_four) {
            SetRam8(kIn4, 0);
        }
        return false;
    }
    // The steps after: from the fourth down. 00B45A on gives each player in state 0206 63 at its +8B first (A5+3EA7,
    // +3F87, +4067).
    bool StepFromFour(M68K &c) { // 00B484 (lea 0x3FDC(a5),a0)
        if (g_four && Ram16(kFourth + 0x28) == 0x206) {
            SetRam8(kFourth + 0x8B, 0x63);
        }
        return DownFrom<0, 7, 0x00B48A>(c);
    }
    bool WaitFromFour(M68K &c) { // 00B7A0 (lea 0x3FDC(a5),a0: the three's controls cleared before it)
        if (g_four) {
            SetRam16(kCtl4, 0);
        }
        return DownFrom<0, 7, 0x00B7A6>(c);
    }

    // --- Joining or playing on: its controls (00C728 by its task's place: this frame's presses), any player's
    // (00C756), and the character it moves to (00C77A: D0 the way, A0 its record) one no other taking part has
    bool JoinControlsFour(M68K &c) { // 00C74A (the third's, and the fourth's place)
        if (!g_four || !IsTask4(c.a[6])) {
            return false;
        }
        SetLow8(c.d[0], Pressed4());
        Return(c);
        return true;
    }
    bool AnyControlsFour(M68K &c) { // 00C778 (rts)
        if (g_four) {
            SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] | Pressed4()));
        }
        return false;
    }
    bool JoinCharacterFour(M68K &c) { // 00C77A
        if (!g_four) {
            return false;
        }
        const int own = Ram16(c.a[6] + 0x20);
        const auto way = static_cast<int8_t>(c.d[0]);
        const uint8_t part = Ram8(kMaskPart);
        auto ch = static_cast<int8_t>(Ram8(c.a[0] + 0x21));
        for (int tries = 0; tries < 16; tries++) {
            if (ch >= 5) {
                ch = 0;
            } else if (ch < 0) {
                ch = 4;
            }
            bool taken = false;
            for (int p = 0; p < 4; p++) {
                if (p != own && (part & (1 << p)) && static_cast<int8_t>(Ram8(Record(p) + 0x21)) == ch) {
                    taken = true;
                }
            }
            if (!taken) {
                break;
            }
            ch = static_cast<int8_t>(ch + way);
        }
        SetRam8(c.a[0] + 0x21, static_cast<uint8_t>(ch));
        SetLow8(c.d[4], static_cast<uint8_t>(ch));
        Return(c);
        c.cycles += 80;
        return true;
    }
    // --- Any player taking part holding (00215A) or pressing (002186) a button (bits 4-5)
    bool AnyHeldFour(M68K &c) { // 002180 (andi.w #$30,d6)
        if (g_four && (Ram8(kMaskPart) & 8)) {
            SetLow8(c.d[6], static_cast<uint8_t>(c.d[6] | (Ram32(kIn4) >> 24)));
        }
        return false;
    }
    bool AnyPressedFour(M68K &c) { // 0021C4 (andi.w #$30,d6)
        if (g_four && (Ram8(kMaskPart) & 8)) {
            SetLow8(c.d[6], static_cast<uint8_t>(c.d[6] | Pressed4()));
        }
        return false;
    }
    // --- The ranking at a game over (00C616: the player's score from 00C6E0, by its task's place, the third's for any
    // past the second; an entry for it put in, 00C644: its +7 the place plus one while its initials are typed, the
    // character times 4 once they are, 00C69A; 00C666 moves on the typing player's place in the entry, A5-378, -2F8,
    // -278 by +7's low bits, when an entry is pushed down). The fourth's: its own score, its entry's +7 80 while it
    // types (none of the three's, nor a character's), and its own task moved on for it.
    constexpr uint8_t kTyping4 = 0x80;
    bool RankScoreFour(M68K &c) { // 00C6E0
        if (!g_four || !IsTask4(c.a[6])) {
            return false;
        }
        c.d[0] = Ram32(kScore4);
        Return(c);
        c.cycles += 30;
        return true;
    }
    bool RankEntryFour(M68K &c) { // 00C644 (move.l d0,(a1)+: A1 the entry, D4 its place times 2)
        if (!g_four || !IsTask4(c.a[6])) {
            return false;
        }
        SetRam32(c.a[1], c.d[0]);
        c.a[1] += 4;
        SetRam32(c.a[6] + 0x50, c.a[1]);
        SetRam32(c.a[1], 0);
        SetRam8(c.a[1] + 3, kTyping4);
        SetRam8(c.a[6] + 0x58, static_cast<uint8_t>(c.d[4]));
        SetRam8(c.a[6] + 0x59, static_cast<uint8_t>(c.d[4]));
        Return(c);
        c.cycles += 90;
        return true;
    }
    bool RankPushedFour(M68K &c) { // 00C666 (A2 the entry pushed down)
        if (!g_four || Ram8(c.a[2] + 7) != kTyping4) {
            return false;
        }
        SetRam32(kTask4 + 0x50, Ram32(kTask4 + 0x50) + 8);
        SetRam8(kTask4 + 0x58, static_cast<uint8_t>(Ram8(kTask4 + 0x58) + 2));
        Return(c);
        c.cycles += 40;
        return true;
    }
} // namespace

void RegisterFourRounds() {
    AddHook(HookAt(0x00AF78), "StopFour", StopFour);
    AddHook(HookAt(0x00AF9A), "ControlsClearedFour", ControlsClearedFour);
    AddHook(HookAt(0x00AFB4), "RecordsFour", RecordsAfterFour<0, 7, 0x00AFA0>);
    AddHook(HookAt(0x00B484), "StepFromFour", StepFromFour);
    AddHook(HookAt(0x00B4A8), "DownStep", DownStep<0>);
    AddHook(HookAt(0x00B4C4), "DownFrom", DownFrom<0, 7, 0x00B4CA>);
    AddHook(HookAt(0x00B4E4), "DownStep", DownStep<0>);
    AddHook(HookAt(0x00B4FE), "DownFrom", DownFrom<0, 7, 0x00B504>);
    AddHook(HookAt(0x00B514), "DownStep", DownStep<0>);
    AddHook(HookAt(0x00B7A0), "WaitFromFour", WaitFromFour);
    AddHook(HookAt(0x00B7B8), "DownStep", DownStep<0>);
    AddHook(HookAt(0x00C74A), "JoinControlsFour", JoinControlsFour);
    AddHook(HookAt(0x00C6E0), "RankScoreFour", RankScoreFour);
    AddHook(HookAt(0x00C644), "RankEntryFour", RankEntryFour);
    AddHook(HookAt(0x00C666), "RankPushedFour", RankPushedFour);
    AddHook(HookAt(0x00C778), "AnyControlsFour", AnyControlsFour);
    AddHook(HookAt(0x00C77A), "JoinCharacterFour", JoinCharacterFour);
    AddHook(HookAt(0x002180), "AnyHeldFour", AnyHeldFour);
    AddHook(HookAt(0x0021C4), "AnyPressedFour", AnyPressedFour);
}

} // namespace cps2recomp
