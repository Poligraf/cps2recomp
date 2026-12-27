// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player (four.cpp): its name in the ranking.
//
// At a player's game over (003A04: 007898) the game asks its best score of the game (A4: kept at each continue, 00343E)
// against the ranking's last (A5-6FA0); not under it, the player gives a name at its panel: "NAME" and three letters
// (A5+600A, +6016 and -6F8F by the player's number, its controls by it too: 0-2), a letter changed with the stick
// (once, or every 8 frames held), set with Shoot (the last two of the 30, 1D a letter back and 1C done; after the third,
// done), a minute at most (0xE10 frames). Then it is put in (007A9C on, with A6 the name; then two seconds waited, 0008C8).
//
// The game's tables are the three's, so the fourth's is the port's, each frame (ContinueFour while its game over is
// shown): the same steps, its letters drawn in its panel by four_panels.cpp, and put in with the third's
// name's place lent (007A9C takes it by D7: kept and put back).
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    constexpr uint32_t kLast = kVars - 0x6FA0;  // the ranking's last score (8 digits)
    constexpr uint32_t kNames = kVars - 0x6F8F; // the three's names being given (4 bytes each)
    constexpr uint32_t kLetters = 0x007DD6;     // the 30 letters (the last two: back and done)
    constexpr uint8_t kBack = 0x1D, kDone = 0x1C;
    constexpr uint16_t kMost = 0xE10;
    constexpr uint32_t kPutting4 = kSpare + 0x7A1; // byte: its name being put in (007A9C, from EntryFour)

    // 007D8E: the name put in, the ranking marked new (A5-6F90 88) and two seconds waited (0008C8): for the fourth's, run
    // from C++, which cannot wait, the mark and back (its GAME OVER is shown for a while after, four_over.cpp)
    bool PutInFour(M68K &c) {
        if (Ram8(kPutting4) == 0) {
            return false;
        }
        SetRam8(kVars - 0x6F90, 0x88);
        Return(c);
        return true;
    }

    bool AtLeast(uint32_t a, uint32_t b) { // (8 digits each, the first the highest)
        for (uint32_t n = 0; n < 8; n++) {
            if (Ram8(a + n) != Ram8(b + n)) {
                return Ram8(a + n) > Ram8(b + n);
            }
        }
        return true;
    }
} // namespace

namespace mercs::four {
// Its best score of the game: at its continue and at its game over (as 00343E keeps the three's)
void KeepBest4() {
    if (!AtLeast(kBest4, kScore4)) {
        for (uint32_t n = 0; n < 8; n++) {
            SetRam8(kBest4 + n, Ram8(kScore4 + n));
        }
    }
}

// Its game over: a name to give, if its best is the ranking's (true: EntryFour takes the frames from now)
bool StartEntry4() {
    KeepBest4();
    if (!AtLeast(kBest4, kLast)) {
        for (uint32_t n = 0; n < 8; n++) {
            SetRam8(kBest4 + n, 0);
        }
        return false;
    }
    SetRam8(kEntry4, 1);
    SetRam8(kEntryLetter4, 0);
    SetRam8(kEntryAt4, 0);
    SetRam8(kEntryHeld4, 0);
    SetRam16(kEntryTime4, 0);
    for (uint32_t n = 0; n < 3; n++) {
        SetRam8(kEntryName4 + n, ' ');
    }
    return true;
}

void RegisterRank() {
    AddHook(0x007D8E, "PutInFour", PutInFour);
}

// Each frame of its entry (as 007930-007A6A)
void EntryFour(M68K &c) {
    if (Ram8(kEntry4) == 0) {
        return;
    }
    uint8_t letter = Ram8(kEntryLetter4), at = Ram8(kEntryAt4);
    const uint8_t now = Ram8(kNew4), held = Ram8(kHeld4);
    bool done = false;
    uint8_t way = now & 3; // (new this frame; else held, every 8 frames: 007964-007982)
    if (way == 0 && (held & 3) != 0) {
        SetRam8(kEntryHeld4, static_cast<uint8_t>(Ram8(kEntryHeld4) + 1));
        if (Ram8(kEntryHeld4) == 8) {
            way = held & 3;
        }
    }
    if (way != 0 || (held & 3) == 0) {
        SetRam8(kEntryHeld4, 0);
    }
    if (way != 0) {
        if (at == 3) {
            letter ^= 1; // (all three given: done or back)
        } else if (way & 1) {
            letter = letter == kBack ? 0 : static_cast<uint8_t>(letter + 1);
        } else {
            letter = letter == 0 ? kBack : static_cast<uint8_t>(letter - 1);
        }
    }
    if ((now & 0x10) != 0) {
        if (letter == kBack) {
            if (at > 0) {
                at--;
                SetRam8(kEntryName4 + at, ' ');
            }
        } else if (letter == kDone) {
            done = true;
        } else if (at < 3) {
            SetRam8(kEntryName4 + at, *Program(kLetters + letter));
            if (++at == 3) {
                letter = kDone;
            }
        }
    }
    SetRam8(kEntryLetter4, letter);
    SetRam8(kEntryAt4, at);
    const uint16_t time = static_cast<uint16_t>(Ram16(kEntryTime4) + 1);
    SetRam16(kEntryTime4, time);
    if (time >= kMost) {
        if (at < 3 && letter < kDone) {
            SetRam8(kEntryName4 + at, *Program(kLetters + letter)); // (as 007A6E: the letter showing given)
        }
        done = true;
    }
    if (!done) {
        return;
    }
    // Put in: the third's name's place lent for it (007A9C: A6 from D7), A4 its best
    uint8_t kept[3];
    for (uint32_t n = 0; n < 3; n++) {
        kept[n] = Ram8(kNames + 8 + n);
        SetRam8(kNames + 8 + n, Ram8(kEntryName4 + n));
    }
    SetRam8(kPutting4, 1);
    CallKeeping(c, 0x007A9C, [&] {
        SetLow16(c.d[7], 2);
        c.a[4] = kBest4;
    });
    SetRam8(kPutting4, 0);
    for (uint32_t n = 0; n < 3; n++) {
        SetRam8(kNames + 8 + n, kept[n]);
    }
    for (uint32_t n = 0; n < 8; n++) {
        SetRam8(kBest4 + n, 0);
    }
    SetRam8(kEntry4, 0);
}
} // namespace mercs::four

} // namespace cps2recomp
