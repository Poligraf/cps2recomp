// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player (four.cpp): a fourth seat in the tank (kind 0F: the vehicle itself touched, 006006).
//
// The game seats a player on an ENTER mark (or touching the vehicle) for 20 frames in the vehicle's next seat by its
// riders' count (+3A); its record keeps the riders at +68-+70 and the marks at +74-+7C (each mark gone as its seat is
// taken). Wrecked (0251CA, 027456), the vehicle throws its riders out around it. The jeep (kind 0E, 005EF4: its
// driving frames are the jeep's own, 024F82) keeps its three seats: with three in, the fourth walks
// (four_world.cpp). The tank, which does not turn (its turret does), has seat 0 driving (026D12) and seats 1 and 2
// standing on its sides at the back (02739C, 0273E8: 0x18 back, 0x1A to each side).
//
// With four in play, the tank has a fourth seat, kept here (its record has no room for it): between the two at the
// back, as they stand, made as the tank comes (its +2C 0F). The tank is boarded by touching it, its ENTER marks
// (+74-+7C) showing its seats: whoever touches it full for 20 frames (the game's wait, 006018; four_world.cpp), or
// stands on the fourth's mark as long, is seated as the game seats its first side rider (+52 1), and put at the fourth
// seat each frame. That mark is a copy of the first, midway between the sides' (+78, +7C) and a little lower, shown
// with the tank's own till its seat is taken. Wrecked (02750E), its rider is thrown out with the others (the fourth
// place round the tank, -8, -8); at the stretch's end (007376) it leaves its seat as they do.
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    constexpr uint32_t kSeatVehicle = kSpare + 0x7B0; // long: the vehicle with a fourth seat (0 none)
    constexpr uint32_t kSeatMark = kSpare + 0x7B4;    // long: its ENTER mark (the copy)
    constexpr uint32_t kSeatRider = kSpare + 0x7B8;   // long: the one in it (0 none)
    constexpr uint32_t kSeatMarkX = kSpare + 0x7BC;   // words: its ENTER mark's place from the vehicle's
    constexpr uint32_t kSeatMarkY = kSpare + 0x7BE;
    constexpr uint32_t kSeatLayer = kSpare + 0x7C1;   // byte: the mark's +28 when shown
    constexpr uint32_t kSeatOn = kSpare + 0x7C2;      // byte: the frames someone has stood on it
    constexpr uint32_t kObjects = kVars - 0x5CE0, kObjects2 = kVars - 0x48D8; // (the objects: 40 of 0x80 in each)
    constexpr uint32_t kObjectSize = 0x80;
    constexpr int kObjectCount = 40;
    constexpr uint8_t kWait = 0x14;
    // The fourth seat's place from the tank's: between its two side riders (0273BA, 027406: -0x18, -0x1A and +0x1A)
    constexpr int16_t kFourthX = -0x18, kFourthY = 0;
    constexpr int16_t kMarkLower = 0x10; // (its mark: the sides' marks' middle, this much lower: up the screen is +2)
    constexpr uint32_t kGuns = kVars - 0x3658; // (each player's gun object, 0x80 apart: hidden while it rides, 005F88)

    // The fourth seat's place (its mark's, and its rider's)
    void FourthPlace(uint32_t vehicle, uint16_t &x, uint16_t &y) {
        x = static_cast<uint16_t>(Ram16(vehicle + kX) + kFourthX);
        y = static_cast<uint16_t>(Ram16(vehicle + kY) + kFourthY);
    }

    uint32_t A(uint32_t a) {
        return a & 0xFFFFFF;
    }
    uint32_t Rider(int n) { // (the four records)
        return n < kPlayers ? Player(n) : kFourth;
    }
    bool InPlay(int n) {
        return n < kPlayers || g_four;
    }

    void RemoveMark() {
        const uint32_t mark = Ram32(kSeatMark);
        if (mark != 0) {
            SetRam8(mark, 0);
        }
        SetRam32(kSeatMark, 0);
        SetRam32(kSeatVehicle, 0);
        SetRam8(kSeatOn, 0);
    }

    // A free object (+0 0): among those the first mark is in, or else in either of the two
    uint32_t FreeObject(uint32_t near) {
        const auto in = [&](uint32_t pool) { return near >= pool && near < pool + kObjectCount * kObjectSize; };
        const bool known = in(kObjects) || in(kObjects2);
        for (const uint32_t pool : {kObjects, kObjects2}) {
            if (known && !in(pool)) {
                continue;
            }
            for (int n = kObjectCount - 1; n >= 0; n--) {
                const uint32_t o = pool + static_cast<uint32_t>(n) * kObjectSize;
                if (Ram8(o) == 0) {
                    return o;
                }
            }
        }
        return 0;
    }

    // A tank with no fourth seat yet and nobody in it (+3A 0): the seat made, and its mark from the tank's first (+74),
    // hidden till SeatFrame shows it
    void MakeSeat(uint32_t vehicle) {
        if (!g_four || Ram32(kSeatVehicle) != 0 || Ram8(vehicle + 0x3A) != 0) {
            return;
        }
        SetRam32(kSeatVehicle, vehicle);
        SetRam32(kSeatMark, 0);
        SetRam32(kSeatRider, 0);
        SetRam8(kSeatOn, 0);
        // (its ENTER mark, a copy of the first, midway between the second's and the third's, the sides', and a little
        // lower; without them, below the fourth seat)
        int16_t markX = static_cast<int16_t>(kFourthX - 0x10), markY = kFourthY;
        const uint32_t left = A(Ram32(vehicle + 0x78)), right = A(Ram32(vehicle + 0x7C));
        if (left != 0 && right != 0 && Ram8(left) != 0 && Ram8(right) != 0) {
            markX = static_cast<int16_t>((static_cast<int16_t>(Ram16(left + kX)) + static_cast<int16_t>(Ram16(right + kX))) / 2 -
                                         static_cast<int16_t>(Ram16(vehicle + kX)) - kMarkLower);
            markY = static_cast<int16_t>((static_cast<int16_t>(Ram16(left + kY)) + static_cast<int16_t>(Ram16(right + kY))) / 2 -
                                         static_cast<int16_t>(Ram16(vehicle + kY)));
        }
        SetRam16(kSeatMarkX, static_cast<uint16_t>(markX));
        SetRam16(kSeatMarkY, static_cast<uint16_t>(markY));
        const uint32_t first = A(Ram32(vehicle + 0x74));
        if (first == 0 || Ram8(first) == 0) {
            return;
        }
        const uint32_t mark = FreeObject(first);
        if (mark == 0) {
            return;
        }
        for (uint32_t n = 0; n < kObjectSize; n += 4) {
            SetRam32(mark + n, Ram32(first + n));
        }
        SetRam32(mark + 0x44, 0x0052E8); // (its frames shown, nothing more: its place is put here)
        SetRam32(mark + 0x48, 0x0052E8);
        SetRam8(mark + 0x2C, 0);         // (not a mark the game seats from: here)
        SetRam32(mark + 0x0E, 0);
        SetRam8(kSeatLayer, Ram8(first + 0x28));
        SetRam8(mark + 0x28, 0xFF);      // (hidden: 005FD2)
        SetRam32(kSeatMark, mark);
    }
    // A tank come with its ENTER marks, none in it yet (its +2C 0F, its marks at +74-+7C): its fourth seat and mark
    // made now, the mark shown with the tank's own
    void FindTank() {
        for (const uint32_t pool : {kObjects, kObjects2}) {
            for (int n = 0; n < kObjectCount; n++) {
                const uint32_t o = pool + static_cast<uint32_t>(n) * kObjectSize;
                if (Ram8(o) >= 0x80 && Ram8(o + 0x2C) == 0x0F && A(Ram32(o + 0x60)) == o && Ram8(o + 0x3A) == 0 &&
                    A(Ram32(o + 0x74)) != 0) {
                    MakeSeat(o);
                    return;
                }
            }
        }
    }

    // Seated as the game seats its side gunner (006026 on, with seat 1)
    void Seat(uint32_t vehicle, uint32_t rider) {
        SetRam8(rider + 0x51, 0x52);
        for (const uint32_t field : {0x4Fu, 0x50u, 0x59u, 0x5Bu, 0x62u, 0x60u, 0x63u, 0x33u, 0x3Au, 0x4Eu, 0x65u}) {
            SetRam8(rider + field, 0);
        }
        SetRam8(rider + 0x53, 0x0F);
        for (const uint32_t field : {0x16u, 0x18u, 0x1Eu, 0x20u}) {
            SetRam16(rider + field, 0);
        }
        SetRam8(rider + 0x52, 1);
        SetRam8(rider + 0x22, Ram8(vehicle + 0x22));
        SetRam8(rider + 0x36, Ram8(vehicle + 0x22));
        SetRam32(rider + 0x54, vehicle);
        SetRam8(rider + 0x58, 0x50);
        const uint32_t gun = IsFourth(rider) ? kCompanion4 : kGuns + kObjectSize * Ram8(rider + kNumber);
        SetRam8(gun + 0x28, 0xFF);
        SetRam32(kSeatRider, rider);
        if (Ram32(kSeatMark) != 0) {
            SetRam8(Ram32(kSeatMark), 0); // (its mark gone, as the game's: 024FFA)
        }
        SetRam32(kSeatMark, 0);
    }

    // 020312: a rider's shots, run right after its place is given (026CF4: 02739C puts the fourth seat's at the first
    // side's): put at the fourth seat first, so that it fires from there
    bool FourthFires(M68K &c) {
        const uint32_t rider = A(c.a[0]), vehicle = Ram32(kSeatVehicle);
        if (g_four && vehicle != 0 && rider == Ram32(kSeatRider) && Ram8(rider + 0x51) == 0x52 &&
            A(Ram32(rider + 0x54)) == vehicle) {
            uint16_t x, y;
            FourthPlace(vehicle, x, y);
            SetRam16(rider + kX, x);
            SetRam16(rider + kY, y);
        }
        return false;
    }

    // 02750E: the tank wrecked (A4), its three riders thrown out: the fourth's too, the fourth place round it
    bool ThrownOut(M68K &c) {
        const uint32_t vehicle = A(c.a[4]);
        if (Ram32(kSeatVehicle) != vehicle) {
            return false;
        }
        const uint32_t rider = Ram32(kSeatRider);
        if (rider != 0) {
            CallKeeping(c, 0x027512, [&] { c.a[2] = rider; });
            SetRam16(rider + 0x3C, Ram16(vehicle + kX));
            SetRam16(rider + kX, static_cast<uint16_t>(Ram16(vehicle + kX) - 8));
            SetRam16(rider + 0x3E, Ram16(vehicle + kY));
            SetRam16(rider + kY, static_cast<uint16_t>(Ram16(vehicle + kY) - 8));
        }
        SetRam32(kSeatRider, 0);
        RemoveMark();
        return false;
    }
} // namespace

namespace mercs::four {
// A new game: none (its mark's object is the game's to clear, as a new game clears them all)
void SeatNewGame() {
    for (const uint32_t a : {kSeatVehicle, kSeatMark, kSeatRider}) {
        SetRam32(a, 0);
    }
    SetRam8(kSeatOn, 0);
}

// The vehicle with the fourth seat (0 none), for the "all aboard" before it sets off (four_world.cpp)
uint32_t SeatVehicle4() {
    return Ram32(kSeatVehicle);
}
// Whether this full vehicle's fourth seat is free; and taken by one who touched the vehicle 20 frames (as the game seats
// one who touches it with a seat free: four_world.cpp)
bool SeatFree4(uint32_t vehicle) {
    return g_four && vehicle != 0 && Ram32(kSeatVehicle) == vehicle && Ram32(kSeatRider) == 0;
}
void SeatTaken4(uint32_t vehicle, uint32_t rider) {
    Seat(vehicle, rider);
}

// Each frame (TurnFour, before the objects move): its mark put by the vehicle and shown when wanted, someone on it 20
// frames seated
void SeatFrame() {
    if (g_four && Ram32(kSeatVehicle) == 0) {
        FindTank();
    }
    const uint32_t vehicle = Ram32(kSeatVehicle);
    if (vehicle == 0) {
        return;
    }
    if (!g_four || Ram8(vehicle) == 0) { // (the vehicle gone)
        SetRam32(kSeatRider, 0);
        RemoveMark();
        return;
    }
    const uint32_t mark = Ram32(kSeatMark);
    if (mark == 0) {
        return;
    }
    const uint16_t x = static_cast<uint16_t>(Ram16(vehicle + kX) + Ram16(kSeatMarkX));
    const uint16_t y = static_cast<uint16_t>(Ram16(vehicle + kY) + Ram16(kSeatMarkY));
    SetRam16(mark + kX, x);
    SetRam16(mark + kY, y);
    // (shown as the tank's own are, till its seat is taken; standing on it seats one once the three are taken, as
    // before that the tank's touch seats by count)
    SetRam8(mark + 0x28, Ram32(kSeatRider) == 0 ? Ram8(kSeatLayer) : 0xFF);
    if (Ram8(vehicle + 0x3A) < 3 || Ram32(kSeatRider) != 0) {
        SetRam8(kSeatOn, 0);
        return;
    }
    for (int n = 0; n < kPlayers + 1; n++) {
        const uint32_t r = Rider(n);
        if (!InPlay(n) || Ram8(r) != 0x80 || Ram8(r + 0x51) != 0) {
            continue;
        }
        const int16_t dx = static_cast<int16_t>(Ram16(r + kX) - x), dy = static_cast<int16_t>(Ram16(r + kY) - y);
        if (dx > -16 && dx < 16 && dy > -16 && dy < 16) {
            SetRam8(kSeatOn, static_cast<uint8_t>(Ram8(kSeatOn) + 1));
            if (Ram8(kSeatOn) >= kWait) {
                Seat(vehicle, r);
            }
            return;
        }
    }
    SetRam8(kSeatOn, 0);
}

// Each frame, after the riders have moved (TurnFour's end): the fourth seat's rider, moved by the side gunner's
// routine to its side, put at the fourth seat
void SeatPlace() {
    const uint32_t vehicle = Ram32(kSeatVehicle), rider = Ram32(kSeatRider);
    if (vehicle == 0 || rider == 0) {
        return;
    }
    if (Ram8(rider + 0x51) != 0x52 || A(Ram32(rider + 0x54)) != vehicle) { // (out of it: the game's own way)
        SetRam32(kSeatRider, 0);
        RemoveMark();
        return;
    }
    uint16_t x, y;
    FourthPlace(vehicle, x, y);
    SetRam16(rider + kX, x);
    SetRam16(rider + kY, y);
}

void RegisterSeat() {
    AddHook(0x020312, "FourthFires", FourthFires);
    AddHook(0x02750E, "ThrownOut4", ThrownOut);
}
// (from four_world.cpp's hooks) 006026: a tank being boarded
void SeatMake(uint32_t tank) {
    MakeSeat(tank);
}
// 0073A0: the stretch's end, the seats left (007376 on: +51 cleared for each in play)
void SeatEnd() {
    const uint32_t rider = Ram32(kSeatRider);
    if (rider != 0 && Ram8(rider) >= 0x40) {
        SetRam8(rider + 0x51, 0);
    }
    SetRam32(kSeatRider, 0);
    RemoveMark();
}
} // namespace mercs::four

} // namespace cps2recomp
