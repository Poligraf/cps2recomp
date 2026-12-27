// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons' fourth player (four.cpp): the game's other places that go through the three by name or by place,
// each done for the fourth too.
//
// - The title with credits comes up when any chute has some (002068: the three's added): the fourth's too.
// - A stage is cleared when each player in the game stands (0057A0: +04 from 0C to 20C): the fourth too.
// - A stage's end heals each player (005B26: 00B16A, +0C the first, +10 the others): the fourth +10.
// - A button of any player in the game hurries the panel task's waits on (00768A): the fourth's too.
// - The ranking's name, its waiting for Start (00A390: the board's byte and Start's bit by place): the fourth's own.
// - When a player is out, the game is over when the other two (by place) are out too (011A00): the other three.
// - At a stage's start four fields of each player are cleared (00AF7C, 00AF90 for each): the fourth's after the third's.
// - The camera follows while anyone is in the game (00E2D6): the fourth alone too.
// - Held by an enemy, a player's buttons pressed get it free (03A156, by place): the fourth's own.
// - A boss going from one player to the next (01AE54: by FF0E47's bits of three, then by name): the next of the four.
// - A player's buttons read by its place (00700C: FF0E18 on): the fourth's its own.
// - Each player's place at a stage's start (010FB6: a table of three by place for each stage, 010FE6): the fourth's
//   across the next along the line the three make, in depth between the second's and the third's (the line's next can
//   be past the floor's edge), not the next stage's first.
// - A player walking to its spot (011924, 011964: a table of three by place, 0119CE) and its sound there (0119C0:
//   7B on by place): the fourth's spot the next along the line, its sound the third's.
#include "four.h"
#include "hook_calls.h"

namespace cps2recomp {

namespace {
    using namespace kod;
    using namespace kod::four;

    bool TitleCreditsUpFour(M68K &c) { // 002074: beq, the three chutes' credits none
        if (g_four && c.flagZ && Ram8(kSlot4 + kCredits) != 0) {
            c.flagZ = false;
        }
        return false;
    }

    bool StageClearFour(M68K &c) { // 0057A0: the three standing
        if (!InPlay4()) {
            return false;
        }
        const uint16_t state = Ram16(kFourth + 0x04);
        if (state < 0x0C || state >= 0x20C) {
            c.pc = 0x0057AE; // (not yet)
            return true;
        }
        return false;
    }

    bool StageEndHealFour(M68K &c) { // 005B50: the three healed
        if (g_four) {
            CallKeeping(c, 0x00B16A, [&] {
                c.a[1] = kFourth;
                c.d[0] = 0x10;
            });
        }
        return false;
    }

    bool AnyButtonFour(M68K &c) { // 00768E: beq, D1 the three in the game added, D0 their buttons
        if (InPlay4()) {
            SetByte(c, 1, static_cast<uint8_t>(c.d[1] + 1));
            SetByte(c, 0, static_cast<uint8_t>(c.d[0] | Ram8(kIn4)));
            c.flagZ = false;
        }
        return false;
    }

    bool NameStartFour(M68K &c) { // 00A3B6: and.b d1,d0 (the board's byte, Start's bit)
        if (g_four && IsFourth(c.a[0])) {
            SetByte(c, 0, static_cast<uint8_t>(~Ram8(kIn4)));
            SetByte(c, 1, 0x80);
        }
        return false;
    }

    bool OthersOutFour(M68K &c) { // 011A00: a player (A0) out; the others asked (011A70: not 0 while one plays on)
        if (!g_four) {
            return false;
        }
        const uint8_t self = Ram8(c.a[0] + kNumber);
        for (int n = 0; n < 4; n++) {
            if (n == self) {
                continue;
            }
            c.a[1] = Player(n);
            Bsr(c, 0x011A70);
            if (!c.flagZ) {
                c.pc = 0x011A6E;
                return true;
            }
        }
        c.pc = 0x011A5E; // (all out)
        return true;
    }

    bool FieldsClearedFour(M68K &c) { // 00AFA0: rts, a player's fields cleared (A0, D0)
        if (g_four && (c.a[0] & 0xFFFFFF) == Player(2)) {
            SetRam8(kFourth + 0x2E, static_cast<uint8_t>(c.d[0]));
            SetRam32(kFourth + 0x50, c.d[0]);
            SetRam32(kFourth + 0x54, c.d[0]);
            SetRam32(kFourth + 0x5C, c.d[0]);
        }
        return false;
    }

    bool CameraAnyFour(M68K &c) { // 00E2EA: beq, none of the three in the game
        if (c.flagZ && InPlay4()) {
            c.flagZ = false;
        }
        return false;
    }

    bool HeldButtonsFour(M68K &c) { // 03A180: not.b d1 (D0 the held player's buttons, D1 the frame before's)
        if (g_four && IsFourth(c.a[1])) {
            SetByte(c, 0, Ram8(kIn4));
            SetByte(c, 1, Ram8(kIn4Before));
        }
        return false;
    }

    bool NextTargetFour(M68K &c) { // 01AE54: two or more in the game, A1 the one it is after
        if (!g_four || (Ram8(kPlaying) & 8) == 0) {
            return false;
        }
        const uint8_t in = Ram8(kPlaying);
        const int self = Ram8(c.a[1] + kNumber) & 3;
        for (int k = 1; k <= 4; k++) {
            const int n = (self + k) & 3;
            if (n != self && ((in >> n) & 1)) {
                c.a[1] = Player(n);
                break;
            }
        }
        SetRam32(c.a[0] + 0x60, c.a[1] & 0xFFFFFF);
        Return(c);
        return true;
    }

    bool ButtonsByPlaceFour(M68K &c) { // 007018: D0 the player's (A2) buttons, read by its place
        if (g_four && IsFourth(c.a[2])) {
            SetByte(c, 0, Ram8(kIn4));
        }
        return false;
    }
    bool StartPlaceFour(M68K &c) { // 010FD4: A4 the table, D0 the stage's row and the place's entry
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        const uint32_t third = c.a[4] + (c.d[0] & 0xFFFF) - 4, second = third - 4;
        // (across the next along the line; in depth between the second and the third, inside the floor: the line's next
        // can be past its edge, where the game would move it as play begins)
        const int16_t x3 = static_cast<int16_t>(c.Read(third, 1)), x2 = static_cast<int16_t>(c.Read(second, 1));
        const int16_t z3 = static_cast<int16_t>(c.Read(third + 2, 1)), z2 = static_cast<int16_t>(c.Read(second + 2, 1));
        SetRam16(c.a[0] + 0x08, static_cast<uint16_t>(x3 + (x3 - x2)));
        SetRam16(c.a[0] + 0x10, static_cast<uint16_t>((z2 + z3) / 2));
        c.pc = 0x010FE0;
        return true;
    }
    constexpr uint16_t kSpot4[2] = {0x0900, 0x0058}; // (the three's: 880/50, 8A0/68, 8E0/70)
    constexpr uint32_t kSpot = kOwn + 0x198;         // (the fourth's spot as the table has them: two words)
    bool SpotFour(M68K &c) { // 011932, 011972: the spot from the table by place (A1 the table, D0 the place's)
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        if (c.pc == 0x011932) {
            c.d[1] = (c.d[1] & 0xFFFF0000) | kSpot4[0];
            c.d[2] = (c.d[2] & 0xFFFF0000) | kSpot4[1];
            c.pc = 0x01193A;
        } else {
            SetRam16(kSpot, kSpot4[0]);
            SetRam16(kSpot + 2, kSpot4[1]);
            c.a[1] = kSpot;
            c.pc = 0x011976;
        }
        return true;
    }
    bool SpotSoundFour(M68K &c) { // 0119C4: jsr, D0 the sound (7B on by place)
        if (g_four && IsFourth(c.a[0])) {
            SetByte(c, 0, 0x7D);
        }
        return false;
    }
} // namespace

namespace kod::four {
void RegisterRest() {
    AddHook(0x007018, "ButtonsByPlaceFour", ButtonsByPlaceFour);
    AddHook(0x010FD4, "StartPlaceFour", StartPlaceFour);
    AddHook(0x011932, "SpotFour", SpotFour);
    AddHook(0x011972, "SpotFour", SpotFour);
    AddHook(0x0119C4, "SpotSoundFour", SpotSoundFour);
    AddHook(0x002074, "TitleCreditsUpFour", TitleCreditsUpFour);
    AddHook(0x0057A0, "StageClearFour", StageClearFour);
    AddHook(0x005B50, "StageEndHealFour", StageEndHealFour);
    AddHook(0x00768E, "AnyButtonFour", AnyButtonFour);
    AddHook(0x00A3B6, "NameStartFour", NameStartFour);
    AddHook(0x011A00, "OthersOutFour", OthersOutFour);
    AddHook(0x00AFA0, "FieldsClearedFour", FieldsClearedFour);
    AddHook(0x00E2EA, "CameraAnyFour", CameraAnyFour);
    AddHook(0x03A180, "HeldButtonsFour", HeldButtonsFour);
    AddHook(0x01AE54, "NextTargetFour", NextTargetFour);
}
} // namespace kod::four

} // namespace cps2recomp
