// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player (four.cpp): its continue, its game over, and the game's own over with it.
//
// Each of the three has a task of the game's (002C3C, 002D14, 002DFC: its Start waited for, then its play) that, when
// the player is out of health (state 20), counts down its continue (0038F0: a digit from 9 to 0, 100 frames each, a
// button pressed to hurry it; Start with a credit continues) and then, the countdown run out, shows its game over (state
// 10, then 0). Whether the game is over is asked there: none of the others in play or counting down (their states, ORed,
// under 0x11: 0034B6, 003666, 00381E), and then whether its task goes back to waiting for Start (any of the others in
// play or counting: 0xE0) or ends. The fourth's state is ORed into each, so that while it plays or counts down the
// game goes on.
//
// The fourth has no task: its countdown is counted here, each frame (ContinueFour, from TurnFour). When it runs out with
// none of the three in play, the game's over is the fourth's: the first of the three's tasks to come by where it waits
// for Start (002EE4) or asks whether to end (003568, 00371C, 0038C8) is sent to its own game over instead (003486,
// 00363A, 0037EE: its GAME OVER shown, then the game's), as if it had been the last.
//
// Elsewhere the game asks whether anyone is in play by the three's states or records: the countdown, which stops the
// game when no one is (003906) and shows the highest digit big then (003950, 003980); the clock, counted while anyone is
// (003A24); and a wait for anyone in play (003C3A).
#include "four.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    constexpr uint32_t kDigits = kVars + 0x6006;   // the three's continue digits (A5+6006-6008)
    constexpr uint32_t kStopped = kVars - 0x7174;  // 0x88: no one in play, the game stopped for the continues (00391A)
    constexpr uint32_t kContinuesOff = kVars - 0x710B;
    constexpr uint32_t kBigDigits = 0x011904;      // the big digits' texts, a long each (0 none: the one to clear)
    constexpr uint32_t kContinueText = 0x01112C;   // "CONTINUE" big, at the picture's middle (00391A, cleared at 002E8A)
    constexpr uint16_t kDigitFrames = 100;         // (00399C: d1 63, dbra)
    constexpr uint16_t kOverFrames = 180;          // its game over shown

    uint32_t Rom32(uint32_t address) {
        const uint8_t *p = Program(address);
        return static_cast<uint32_t>(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3];
    }
    uint8_t ThreeStates() {
        return static_cast<uint8_t>(Ram8(kPlayerState) | Ram8(kPlayerState + 1) | Ram8(kPlayerState + 2));
    }
    uint8_t State4() {
        return g_four ? Ram8(kState4) : 0;
    }
    bool AnyInPlay() {
        return ((ThreeStates() | State4()) & 0xC0) != 0;
    }
    // Its digit, while it counts down (else none: 0)
    uint8_t Digit4() {
        return State4() == 0x20 && Ram8(kDigit4) <= 9 ? Ram8(kDigit4) : 0;
    }

    // A digit shown (0038F0: 003938): with no one in play, the highest of the countdowns big (003950-003998)
    void ShowDigit(M68K &c, uint8_t digit) {
        if (AnyInPlay()) {
            return;
        }
        uint8_t most = std::max({Ram8(kDigits), Ram8(kDigits + 1), Ram8(kDigits + 2)});
        if (digit >= most) {
            CallKeeping(c, 0x000C3A, [&] { c.a[0] = Rom32(kBigDigits + 4u * digit); });
        }
    }

    void Keep(uint32_t from, uint32_t to) {
        SetRam8(kFourth + to, Ram8(kFourth + from));
    }
    // Its countdown run out (003486 for the first): its game over shown; with none of the three in play or counting
    // down (0034B6), the game's
    void Over() {
        for (const uint32_t kept : {0x2Du, 0x4Bu, 0x4Au, 0x41u, 0x35u}) { // (003486: nothing kept for the next game)
            SetRam8(kFourth + kept, 0);
        }
        SetRam8(kState4, 0x10);
        SetRam8(kDigit4, 0);
        SetRam16(kOverTime4, kOverFrames);
        StartEntry4(); // (its name, if its best is the ranking's: 003A04)
        if (ThreeStates() < 0x11) {
            SetRam8(kGameOver4, 1);
        }
    }

    // The game's own "anyone else in play" ORs (D0): the fourth's state with them
    bool OrState4(M68K &c) {
        SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] | State4()));
        return false;
    }
    // ... and its record's (+0: 80 in play, 20 falling), with the three's
    bool OrRecord4(M68K &c) {
        if (g_four) {
            SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] | Ram8(kFourth)));
        }
        return false;
    }
    // 003980: the highest of the three's digits (D0), against the one counting down's (A1): the fourth's too
    bool MostDigit4(M68K &c) {
        if (Digit4() > static_cast<uint8_t>(c.d[0])) {
            SetLow8(c.d[0], Digit4());
        }
        return false;
    }

    // Where one of the three's tasks waits for its Start (002EE4: A1 where it goes on, the player's) or asks whether to
    // end (after its game over): the fourth's game over is the game's, this task's own game over, and so the game's
    bool GameOverBy(M68K &c, uint32_t over) {
        if (!g_four || Ram8(kGameOver4) == 0) {
            return false;
        }
        SetRam8(kGameOver4, 0);
        c.pc = over;
        return true;
    }
    bool WaitingStart(M68K &c) { // 002EE4
        const uint32_t then = c.a[1] & 0xFFFFFF;
        return GameOverBy(c, then == 0x002C50 ? 0x003486 : then == 0x002D38 ? 0x00363A : 0x0037EE);
    }
    bool EndFirst(M68K &c) { // 003568
        return GameOverBy(c, 0x003486);
    }
    bool EndSecond(M68K &c) { // 00371C
        return GameOverBy(c, 0x00363A);
    }
    bool EndThird(M68K &c) { // 0038C8
        return GameOverBy(c, 0x0037EE);
    }
} // namespace

namespace mercs::four {
// Each frame of play (from TurnFour): its countdown, as 0038F0 counts the three's, and its game over's time
void ContinueFour(M68K &c) {
    const uint8_t state = Ram8(kState4);
    if (state == 0x10) {
        if (Ram8(kEntry4) != 0) { // (its name for the ranking first: four_rank.cpp)
            EntryFour(c);
            return;
        }
        const uint16_t left = Ram16(kOverTime4);
        SetRam16(kOverTime4, static_cast<uint16_t>(left > 0 ? left - 1 : 0));
        if (left <= 1) {
            SetRam8(kState4, 0);
        }
        return;
    }
    if (state != 0x20) {
        return;
    }
    uint8_t digit = Ram8(kDigit4);
    if (digit == kDigitNew) { // (just out: 0038F0)
        // (one fewer in the game's count, as 00341A does for the three before their countdown; a continue joins
        // again through 003062, one more. A join kept out of the count, four.cpp's LeftCounted, taken back instead)
        if (Ram8(kInHeld4) != 0 && Ram8(kInCount) == 3) {
            SetRam8(kInHeld4, static_cast<uint8_t>(Ram8(kInHeld4) - 1));
        } else if (Ram8(kInCount) != 0) {
            SetRam8(kInCount, static_cast<uint8_t>(Ram8(kInCount) - 1));
        }
        if (Ram8(kContinuesOff) != 0 || (c.Read(0x80001E, 0) & 0x40) != 0) {
            Over();
            return;
        }
        if (!AnyInPlay()) {
            SetRam8(kStopped, 0x88);
            CallKeeping(c, 0x000D9E, [&] { c.a[0] = kContinueText; });
        }
        SetRam8(kDigit4, 9);
        SetRam16(kCount4, kDigitFrames);
        ShowDigit(c, 9);
        return;
    }
    if (Ram8(kContinuesOff) != 0) { // (0039A0: a mission's end, the countdown over)
        Over();
        return;
    }
    // Start held with a credit (0039A8): continued (0039F0: one credit, whatever a Start takes; the big digit cleared)
    if ((Ram8(kHeld4) & 0x80) != 0 && Ram8(SlotOf4() + 7) != 0) {
        SetRam8(kDigit4, 0);
        CallKeeping(c, 0x000A06, [&] { c.a[0] = SlotOf4(); });
        CallKeeping(c, 0x000CA2, [&] { c.a[0] = Rom32(kBigDigits); });
        Keep(0x31, 0x4B), Keep(0x37, 0x41), Keep(0x38, 0x4A), Keep(0x2C, 0x2D); // (00341E: what 00301C puts back)
        KeepBest4(); // (00343E: its score from 0 again, its best kept for the ranking)
        if (Ram8(kVars - 0x7181) != 0) { // (a mission's opening or the scene between: brought in after it, as 002F50)
            SetRam8(kState4, 0x40);
            return;
        }
        JoinNow(c, false);
        return;
    }
    uint16_t count = Ram16(kCount4);
    if ((Ram8(kNew4) & 0x30) != 0) { // (a button: hurried, 0039C6)
        count = 1;
    }
    if (--count > 0) {
        SetRam16(kCount4, count);
        return;
    }
    if (digit == 0) {
        Over();
        return;
    }
    digit--;
    SetRam8(kDigit4, digit);
    SetRam16(kCount4, kDigitFrames);
    ShowDigit(c, digit);
}

void RegisterOver() {
    AddHook(0x0034BE, "OverFirstAsks4", OrState4);
    AddHook(0x003672, "OverSecondAsks4", OrState4);
    AddHook(0x003826, "OverThirdAsks4", OrState4);
    AddHook(0x003568, "EndFirst4", EndFirst);
    AddHook(0x003570, "EndFirstAsks4", OrState4);
    AddHook(0x00371C, "EndSecond4", EndSecond);
    AddHook(0x003724, "EndSecondAsks4", OrState4);
    AddHook(0x0038C8, "EndThird4", EndThird);
    AddHook(0x0038D0, "EndThirdAsks4", OrState4);
    AddHook(0x002EE4, "WaitingStart4", WaitingStart);
    AddHook(0x003912, "ContinueStops4", OrState4);
    AddHook(0x00395C, "ContinueBig4", OrState4);
    AddHook(0x003980, "ContinueMost4", MostDigit4);
    AddHook(0x003A30, "ClockCounts4", OrRecord4);
    AddHook(0x003C46, "AnyoneIn4", OrRecord4);
}
} // namespace mercs::four

} // namespace cps2recomp
