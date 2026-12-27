// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player (four.cpp): the places in play where the game goes through the three by name, and the fourth
// is one more.
//
// - Nothing walks through a player: a player moving is kept from the two others (006754 by its box, 0068AE by its
//   other box: the others named at A5-48E0 and -48DC before it moves), and the objects that block are kept from the
//   three (0067B4, 00690E). The fourth is one more other for each of the three, the third for the fourth (whose others
//   are the first and second, four.cpp), and one more player for the objects.
// - The enemies' shots are moved while any player is in play (0054D0), and the clock running out ends each player in
//   play (003AC4: 003B1E).
// - The vehicles (a boat, a truck, ...): all the players in play aboard (+51 52, +65 41) start them (00717E, 00725C);
//   then their seats are left (007376). The tank has a fourth seat, four_seat.cpp's.
// - A box's items: one for each player there (02BB42: bits and a count by the three's states; its table has room for
//   three): the fourth takes the place of one not there.
// - The mission's start: its scene is cut short by any player's button (007666).
// - The mission's tally: the vitality bonus, 16 of health back to each in play (0085FA), and the bars filled to it
//   (00866E: 004828 for each, until all are full).
// - The game over's wait for the others' countdowns (007DF4) and the ranking's sound for the last one (0078C2).
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    bool There4() { // (as the game asks it of the three's records: 40 or more)
        return g_four && Ram8(kFourth) >= 0x40;
    }
    uint8_t State4() {
        return g_four ? Ram8(kState4) : 0;
    }

    // --- Nothing walks through a player. The game's test (A0 against A2) leaves Z clear on a touch, and the routine
    // returns then; the fourth tested the same, after the game's own
    bool Touch(M68K &c, uint32_t other, uint32_t test) {
        if ((c.a[0] & 0xFFFFFF) == other || Ram8(other) < 0x40) {
            return false;
        }
        const Kept kept(c);
        c.a[2] = other;
        Bsr(c, test);
        if (!c.flagZ) {
            Return(c);
            return true;
        }
        kept.Put(c);
        return false;
    }
    uint32_t OtherFor(M68K &c) { // (the one more other: the fourth's third, the three's fourth)
        return IsFourth(c.a[0]) ? Player(2) : kFourth;
    }
    bool OthersBox(M68K &c) { // 006784: past the two others (006754)
        return g_four && Ram8(kFourth) != 0 && Touch(c, OtherFor(c), 0x00684A);
    }
    bool OthersBox2(M68K &c) { // 0068DE: past the two others (0068AE)
        return g_four && Ram8(kFourth) != 0 && Touch(c, OtherFor(c), 0x0069F8);
    }
    bool PlayersBox(M68K &c) { // 0067FC: past the three (0067B4)
        return There4() && Touch(c, kFourth, 0x00684A);
    }
    bool PlayersBox2(M68K &c) { // 006956: past the three (00690E)
        return There4() && Touch(c, kFourth, 0x0069A4);
    }

    // The fourth's record ORed with the three's (D0)
    bool OrRecord(M68K &c) {
        if (g_four) {
            SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] | Ram8(kFourth)));
        }
        return false;
    }

    // 0051FE: each player's +50 counts the frames its +4F is set, and +4F is cleared (0051C2 on, the three's)
    bool CountFour(M68K &) {
        if (!g_four) {
            return false;
        }
        SetRam8(kFourth + 0x50, Ram8(kFourth + 0x4F) != 0 ? static_cast<uint8_t>(Ram8(kFourth + 0x50) + 1) : 0);
        SetRam8(kFourth + 0x4F, 0);
        return false;
    }
    // 005AB8: a player with +80 set has its +82 moved 16 back (005A8E on, the three's)
    bool BackFour(M68K &) {
        if (g_four && Ram8(kFourth + 0x80) != 0) {
            SetRam16(kFourth + 0x82, static_cast<uint16_t>(Ram16(kFourth + 0x82) - 0x10));
        }
        return false;
    }
    // 003AFA: the clock out: each player in play ended (003B1E)
    bool TimeUpFour(M68K &c) {
        if (There4()) {
            CallFor4(c, 0x003B1E);
        }
        return false;
    }

    // --- The vehicles. One of seats (005F00, 006012: a player on an ENTER mark 20 frames) gives the next seat by its
    // riders' count (+3A): its record has three (riders +68-+70, marks +74-+7C). With three aboard, none more (it would
    // be written over the marks; the fourth seat is four_seat.cpp's). The vehicle's body counts as a mark too (its +2C):
    // touching it holds a player still while counting (+4F). A full one with its fourth seat free seats the one who
    // touches it there, as the game's seats; any other full one is let alone, as when riding (005EF8): the one out,
    // held there (or driven into: in its box, it could not move off), could not get away.
    constexpr int kSeats = 3;
    bool Full(uint32_t vehicle) {
        return Ram8((vehicle & 0xFFFFFF) + 0x3A) >= kSeats;
    }
    bool NoSeat(M68K &c, uint32_t vehicle, bool touched) { // (as 005F0C's way out: move.l (a7)+,d0; rts)
        vehicle &= 0xFFFFFF;
        if (!g_four || !Full(vehicle)) {
            return false;
        }
        if (SeatFree4(vehicle)) {
            if (touched) {
                return false; // (held and counted, as the game's: 005F00, 006012)
            }
            SeatTaken4(vehicle, c.a[1] & 0xFFFFFF);
        }
        c.d[0] = Ram32(c.a[7]);
        c.a[7] += 4;
        Return(c);
        return true;
    }
    bool TouchedFull(M68K &c) { // 005EF4 (A0 the mark, its +60 the vehicle)
        return NoSeat(c, Ram32((c.a[0] & 0xFFFFFF) + 0x60), true);
    }
    bool TouchedFull2(M68K &c) { // 006006 (A0 the vehicle)
        return NoSeat(c, c.a[0], true);
    }
    bool BoardFour(M68K &c) { // 005F14 (A0 the mark, its +60 the vehicle)
        return NoSeat(c, Ram32((c.a[0] & 0xFFFFFF) + 0x60), false);
    }
    bool BoardFour2(M68K &c) { // 006026 (A0 the vehicle)
        SeatMake(c.a[0] & 0xFFFFFF); // (its fourth seat, if it is not made yet)
        return NoSeat(c, c.a[0], false);
    }
    // Before a vehicle sets off, all in play aboard (D1, and D4, ANDed from each one's +51, +65: 52, 41 for one not in
    // play); the fourth too, unless the vehicle (A5-711C, -7116) is full with no fourth seat (four_seat.cpp)
    bool Waits4(uint32_t vehicle) {
        const uint32_t v = Ram32(vehicle) & 0xFFFFFF;
        return There4() && !(Ram8(kFourth + 0x51) == 0 && Full(v) && SeatVehicle4() != v);
    }
    bool AboardFour(M68K &c) { // 0071C8
        if (Waits4(kVars - 0x711C)) {
            SetLow8(c.d[1], static_cast<uint8_t>(c.d[1] & Ram8(kFourth + 0x51)));
        }
        return false;
    }
    bool AboardFour2(M68K &c) { // 0072BE
        if (Waits4(kVars - 0x7116)) {
            SetLow8(c.d[1], static_cast<uint8_t>(c.d[1] & Ram8(kFourth + 0x51)));
            SetLow8(c.d[4], static_cast<uint8_t>(c.d[4] & Ram8(kFourth + 0x65)));
        }
        return false;
    }
    bool SeatFour(M68K &c) { // 0073A0
        if (There4()) {
            SetRam8(kFourth + 0x51, 0);
        }
        SeatEnd(); // (the fourth seat's rider too, four_seat.cpp)
        return false;
    }

    // --- The first mission's opening: the helicopter (02BB3E) drops a figure for each of the three waiting (02BB7E,
    // 02BBDA, 02BC36: their frames from 02CA82's lists, by who is waiting), each landing, walking a few steps its own
    // way (frames 8000: 12, 11, 10) and stopping where the player is then put (007744's places). The fourth's: after the
    // third's, the first's frames in its colours, walking one way further (0F), its place where it stops (OpeningFour).
    constexpr uint32_t kFigureFrames = kSpare + 0xE00; // the frames (0x200)
    void MakeFigureFrames() {
        constexpr uint32_t kFrom = 0x02CACE; // (the first's, with all three)
        uint32_t from = kFrom, to = kFigureFrames;
        auto rom16 = [](uint32_t a) { return static_cast<uint16_t>((Program(a)[0] << 8) | Program(a)[1]); };
        auto rom32 = [&](uint32_t a) { return (static_cast<uint32_t>(rom16(a)) << 16) | rom16(a + 2); };
        for (int n = 0; n < 64; n++) {
            const uint16_t w = rom16(from);
            if (w == 0x0000) { // (a call)
                SetRam16(to, 0), SetRam32(to + 2, rom32(from + 2));
                from += 6, to += 6;
                continue;
            }
            if (w == 0xFFFF) { // (round again: its place in the copy)
                SetRam16(to, 0xFFFF), SetRam32(to + 2, kFigureFrames + (rom32(from + 2) - kFrom));
                return;
            }
            SetRam16(to, w);
            SetRam16(to + 2, rom16(from + 2));
            SetRam16(to + 4, static_cast<uint16_t>((rom16(from + 4) & ~0x1F) | kColours4));
            const uint16_t next = rom16(from + 6);
            SetRam16(to + 6, next);
            SetRam16(to + 8, next == 0x8000 ? 0x000F : rom16(from + 8)); // (its steps' way)
            from += 10, to += 10;
        }
    }
    bool FigureFour(M68K &c) { // 02BC86: the third's figure made, or not (A2 the helicopter)
        if (!g_four || Ram8(kState4) != 0x40) {
            return false;
        }
        if (Ram32(kFigure4) != 0) {
            return false;
        }
        uint32_t slot = 0;
        for (uint32_t a = 0xFF2320; a < 0xFF2320 + 0x80 * 0x28; a += 0x80) {
            if (Ram8(a) == 0) {
                slot = a;
                break;
            }
        }
        if (slot == 0) {
            return false;
        }
        MakeFigureFrames();
        SetRam8(kVars - 0x716A, 0);
        CallKeeping(c, 0x0066B6, [&] {
            c.a[0] = slot;
            c.a[1] = 0x02C2D8;
        });
        SetRam16(slot + 2, Ram16(kVars - 0x58DE));
        SetRam16(slot + 6, Ram16(kVars - 0x58DA));
        SetRam8(slot + 0x50, 1);
        SetRam32(slot + 0x4C, kFigureFrames);
        SetRam32(kFigure4, slot);
        return false;
    }
    bool FigureKept(M68K &) { // 0076B2: the scene's objects about to be cleared
        const uint32_t figure = Ram32(kFigure4);
        if (figure != 0) {
            SetRam16(kFigureAt4, Ram16(figure + 2));
            SetRam16(kFigureAt4 + 2, Ram16(figure + 6));
            SetRam32(kFigure4, 0);
        }
        return false;
    }

    // 007676: the mission's scene cut short by a button new this frame (D0: the three's): the fourth's too
    bool SkipFour(M68K &c) {
        if (g_four) {
            SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] | Ram8(kNew4)));
        }
        return false;
    }

    // --- The tally's vitality bonus
    bool VitalityFour(M68K &) { // 008660
        if (There4()) {
            const unsigned health = Ram8(kFourth + kHealth) + 0x10u, most = Ram8(kFourth + kHealthMost);
            SetRam8(kFourth + kHealth, static_cast<uint8_t>(health < most ? health : most));
        }
        return false;
    }
    bool VitalityBarFour(M68K &c) { // 0086F6 (D1-D3 88 for each whose bar is full)
        if (!There4()) {
            return false;
        }
        BarFour(c);
        if (Ram8(kFourth + kHealth) != Ram8(kFourth + 0x39)) {
            SetLow8(c.d[1], 0); // (not done: the loop goes on)
        }
        return false;
    }

    // --- An item touched (005942 on, D7 the player: 1-3; the fourth's 4, four.cpp's ContactFour): its points the
    // fourth's (005D46: the shooter's bits, C0), and its Mega Crash item's count not drawn in the third's panel (005E14,
    // 005E84: its own is drawn from its record, four_panels.cpp)
    bool ItemPointsFour(M68K &c) { // 005D62
        if ((c.d[7] & 0xFFFF) == 4) {
            SetLow8(c.d[0], 0xC0);
        }
        return false;
    }
    bool MegaCrashItemFour(M68K &c, uint32_t sound) { // (move.b d0,0x2C(a1); move.l a0,-(a7); then on at the sound)
        if ((c.d[7] & 0xFFFF) != 4) {
            return false;
        }
        SetRam8((c.a[1] & 0xFFFFFF) + kMegaCrash, static_cast<uint8_t>(c.d[0]));
        c.a[7] -= 4;
        SetRam32(c.a[7], c.a[0]);
        c.pc = sound;
        return true;
    }
    bool MegaCrashItemFour1(M68K &c) { // 005E30
        return MegaCrashItemFour(c, 0x005E78);
    }
    bool MegaCrashItemFour2(M68K &c) { // 005EA0
        return MegaCrashItemFour(c, 0x005EE8);
    }

    // The states ORed (D0): the fourth's with the three's
    bool OrState(M68K &c) {
        SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] | State4()));
        return false;
    }
    // 007E08 (beq: none of the three in the game): the fourth in it too
    bool AnyoneFour(M68K &c) {
        if (State4() != 0) {
            c.flagZ = false;
        }
        return false;
    }
} // namespace

namespace mercs::four {
void RegisterWorld() {
    AddHook(0x006784, "OthersBox4", OthersBox);
    AddHook(0x0068DE, "OthersBox2_4", OthersBox2);
    AddHook(0x0067FC, "PlayersBox4", PlayersBox);
    AddHook(0x006956, "PlayersBox2_4", PlayersBox2);
    AddHook(0x0054DC, "EnemyShots4", OrRecord);
    AddHook(0x0051FE, "Count4", CountFour);
    AddHook(0x005AB8, "Back4", BackFour);
    AddHook(0x003AFA, "TimeUp4", TimeUpFour);
    AddHook(0x00718A, "VehicleAny4", OrRecord);
    AddHook(0x0071C8, "Aboard4", AboardFour);
    AddHook(0x007268, "VehicleAny4_2", OrRecord);
    AddHook(0x0072BE, "Aboard4_2", AboardFour2);
    AddHook(0x0073A0, "Seat4", SeatFour);
    AddHook(0x005EF4, "TouchedFull4", TouchedFull);
    AddHook(0x006006, "TouchedFull4_2", TouchedFull2);
    AddHook(0x005F14, "Board4", BoardFour);
    AddHook(0x006026, "Board4_2", BoardFour2);
    AddHook(0x02BC86, "Figure4", FigureFour);
    AddHook(0x0076B2, "FigureKept4", FigureKept);
    AddHook(0x007676, "Skip4", SkipFour);
    AddHook(0x008660, "Vitality4", VitalityFour);
    AddHook(0x0086F6, "VitalityBar4", VitalityBarFour);
    AddHook(0x0078CE, "RankingLast4", OrState);
    AddHook(0x007E08, "Anyone4", AnyoneFour);
    AddHook(0x005D62, "ItemPoints4", ItemPointsFour);
    AddHook(0x005E30, "MegaCrashItem4", MegaCrashItemFour1);
    AddHook(0x005EA0, "MegaCrashItem4_2", MegaCrashItemFour2);
}
} // namespace mercs::four

} // namespace cps2recomp
