// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player (four.cpp): the enemies choosing whom to go for. Each way the game chooses is written out for
// the three (a player is there while its record's +0 is not 0); the fourth is one more there, after the third:
//
// - the one furthest up the stage (its +2 the most: 03D5F2, 0467A4, 050DA0),
// - the nearest across the stage (its +6: 03D63C, 04E0B6),
// - anyone close behind (03D794, 047F10: then the enemy goes on as it is),
// - the one with the most health (0466EE),
// - the best by a measure of the game's (006A50, by the enemy's table: 02D6CA),
// - one at random (000EC2, from a table by who is there: 26 places ask it).
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    constexpr uint32_t kRandom = kVars - 0x7FFD; // a byte of the game's random numbers (000B00 makes them)

    int16_t X(uint32_t record) {
        return static_cast<int16_t>(Ram16(record + 2));
    }
    uint16_t Across(uint32_t record, uint32_t enemy) { // (|its +6 less the enemy's|, as 03D648 works it out)
        const uint16_t a = Ram16(record + 6), b = Ram16(enemy + 6);
        return static_cast<uint16_t>(a >= b ? a - b : b - a);
    }
    bool Is(uint32_t a, uint32_t record) {
        return (a & 0xFFFFFF) == record;
    }

    // 03D638: the one furthest up (D0 the most of the first two, A1 the one; the third is taken without D0)
    bool FrontFour(M68K &c) {
        if (!InPlay4()) {
            return false;
        }
        uint16_t most = 0; // (the three's own, worked out as 03D5F2 does: A1 is not a sure sign of the third taken)
        for (int n = 0; n < kPlayers; n++) {
            if (Ram8(Player(n)) != 0 && Ram16(Player(n) + 2) > most) {
                most = Ram16(Player(n) + 2);
            }
        }
        if (Ram16(kFourth + 2) > most) {
            SetLow16(c.d[0], Ram16(kFourth + 2));
            c.a[1] = kFourth;
        }
        return false;
    }
    // 03D6A4: the nearest across (D0 the least of the first two, A1 the one)
    bool NearFour(M68K &c) {
        if (!InPlay4()) {
            return false;
        }
        const uint32_t enemy = c.a[0];
        uint16_t least = 0xFFFF; // (as 03D63C on)
        for (int n = 0; n < kPlayers; n++) {
            if (Ram8(Player(n)) != 0 && Across(Player(n), enemy) <= least) {
                least = Across(Player(n), enemy);
            }
        }
        if (Across(kFourth, enemy) <= least) {
            c.a[1] = kFourth;
        }
        return false;
    }
    // 03D7E2: no one within the enemy's +66 behind it (D0 its +2): the fourth may be
    bool BehindFour(M68K &c) {
        const uint32_t enemy = c.a[0];
        if (!InPlay4() || Ram16(enemy + 0x66) == 0) {
            return false;
        }
        if (static_cast<int16_t>(X(enemy) - X(kFourth)) < static_cast<int16_t>(Ram16(enemy + 0x66))) {
            c.pc = 0x03D7EA;
            return true;
        }
        return false;
    }
    // 047F5E: no one within 0x60 behind it: the fourth may be
    bool Behind60Four(M68K &c) {
        if (InPlay4() && static_cast<int16_t>(X(c.a[0]) - X(kFourth)) < 0x60) {
            c.pc = 0x047F6A;
            return true;
        }
        return false;
    }
    // 050DEA: the one furthest up (as 03D638)
    bool FrontFour2(M68K &c) {
        return FrontFour(c);
    }
    // 0467E2: the furthest up of those playing (D0)
    bool FrontPlayingFour(M68K &c) {
        if (g_four && Ram8(kFourth) == kStatePlaying && Ram16(kFourth + 2) >= static_cast<uint16_t>(c.d[0])) {
            SetLow16(c.d[0], Ram16(kFourth + 2));
        }
        return false;
    }
    // 046716: the one with the most health (A2; the game does not ask who is there)
    bool HealthiestFour(M68K &c) {
        if (InPlay4() && Ram8(kFourth + kHealth) > Ram8(c.a[2] + kHealth)) {
            c.a[2] = kFourth;
        }
        return false;
    }
    // 04E10A: the three's distances across (D1-D3, 0 for one not there) and records (A1-A3), the nearest of those there
    // taken after: the fourth in the place of one not there, or of the furthest
    bool NearestFour(M68K &c) {
        if (!InPlay4()) {
            return false;
        }
        const uint16_t d4 = Across(kFourth, c.a[0]);
        int worst = -1;
        for (int n = 1; n <= 3; n++) {
            if (Ram8(c.a[n]) == 0) {
                worst = n;
                break;
            }
            if (worst < 0 || static_cast<uint16_t>(c.d[n]) > static_cast<uint16_t>(c.d[worst])) {
                worst = n;
            }
        }
        if (Ram8(c.a[worst]) == 0 || d4 < static_cast<uint16_t>(c.d[worst])) {
            c.d[worst] = d4;
            c.a[worst] = kFourth;
        }
        return false;
    }
    // 02D790: the one with the least of 006A50's measure (+61-63 the three's, D1 1-3 the one taken, A1 its record): the
    // fourth's measure worked out; 02D7B8 then puts the one taken's in the enemy's +60
    bool MeasuredFour(M68K &c) {
        if (!InPlay4()) {
            return false;
        }
        const uint32_t enemy = c.a[0];
        const uint8_t own = static_cast<uint8_t>(CallForD0(c, 0x006A50, [&] {
            c.a[1] = kFourth;
            c.a[2] = 0x02E0BA;
        }));
        SetRam8(kMeasure4, own); // (its measure, whoever is taken: 02D7B8 reads it if the fourth is)
        if (Is(c.a[1], kFourth)) {
            SetLow8(c.d[1], 0); // (taken already, at random: 000EC2)
            return false;
        }
        const int taken = static_cast<int>(c.d[1] & 0xFF);
        const uint8_t best = taken >= 1 && taken <= 3 ? Ram8(enemy + 0x60 + static_cast<uint32_t>(taken)) : 0xFF;
        if (own < best) {
            c.a[1] = kFourth;
            SetLow8(c.d[1], 0);
        }
        return false;
    }
    bool MeasuredTaken(M68K &c) { // 02D7B8
        if (g_four && Is(Ram32(c.a[0] + 0x74), kFourth)) {
            SetLow8(c.d[0], Ram8(kMeasure4));
        }
        return false;
    }
    // 000EC2, 000F24: one at random (A1): with no one else there, the fourth; else the fourth as often as each of them
    int Others() {
        int n = 0;
        for (int p = 0; p < kPlayers; p++) {
            n += Ram8(Player(p)) != 0;
        }
        return n;
    }
    bool RandomAlone(M68K &c) { // 000EC2
        if (!InPlay4() || Others() != 0) {
            return false;
        }
        c.a[1] = kFourth;
        c.pc = Ram32(c.a[7]); // (rts)
        c.a[7] += 4;
        return true;
    }
    bool RandomFour(M68K &c) { // 000F24: one of the three taken
        if (InPlay4() && (Ram8(kRandom) >> 4) % (Others() + 1) == 0) {
            c.a[1] = kFourth;
        }
        return false;
    }
} // namespace

namespace mercs::four {
void RegisterTargets() {
    AddHook(0x03D638, "FrontFour", FrontFour);
    AddHook(0x03D6A4, "NearFour", NearFour);
    AddHook(0x03D7E2, "BehindFour", BehindFour);
    AddHook(0x047F5E, "Behind60Four", Behind60Four);
    AddHook(0x050DEA, "FrontFour2", FrontFour2);
    AddHook(0x0467E2, "FrontPlayingFour", FrontPlayingFour);
    AddHook(0x046716, "HealthiestFour", HealthiestFour);
    AddHook(0x04E10A, "NearestFour", NearestFour);
    AddHook(0x02D790, "MeasuredFour", MeasuredFour);
    AddHook(0x02D7B8, "MeasuredTaken", MeasuredTaken);
    AddHook(0x000EC2, "RandomAlone", RandomAlone);
    AddHook(0x000F24, "RandomFour", RandomFour);
}
} // namespace mercs::four

} // namespace cps2recomp
