// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player (four.cpp): from one mission to the next.
//
// The tally first (008074 on): the fourth has the time's bonus, its Mega Crashes' and its Mega Crashes made 3 as the
// three have them (its column is drawn by four_panels.cpp). Then the mission's end (008772) clears the shots, keeps each
// player's record's first word, and its +0 cleared hides the players through the scene between the missions; after it
// (00896C) a player who was there is in play again (+0 80, +28 4), one who was falling or out (+0 under 40) counting
// down its continue (state 20), and each record made ready (008CD0); then the players are put where the next mission begins (008A6E: a table's places by which are there). The
// fourth the same: kept and hidden at 008784, back at 00896C, and placed beside the last of the three there at 008A9E
// (alone, at the first's place by the table, 008E16's second). The scene's picture of the Merc with the most health
// left is the fourth's when it has the most: the first's, turned left to right, in its green.
#include "four.h"

#include <initializer_list>

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    constexpr uint32_t kKept4 = kSpare + 0x710;  // word: its record's first word, kept through the scene
    constexpr uint8_t kPoints4 = 0xC3;           // a tally's step of points to the fourth (000A2A: the shooter's bits, 3)

    // --- The picture between missions (008812-008836: of the one with the most health left, +25, the table at 009C0A
    // by which: parts made as objects by 00D2C8, each centred on its +2 and +6, in objects' colours 0, drawn by 005BD4).
    // The fourth's, when its health is the most (as the game picks, the later of those even): the first's (its Merc),
    // each part's place turned across the picture's middle (+6 0x80) and drawn turned (attributes' bit 6) in its colours:
    // its parts in colours 0 (the Merc's) and 1 (the rifle's and trousers': its pure blues), each made green by four.cpp's
    // Colours: 0 as the fourth's always is (16), 1 into 1C while the picture is shown (1C kept and put back).
    constexpr uint32_t kParts4 = kSpare + 0x734;     // the parts' records: 8 longs
    constexpr int kParts = 8;
    bool PictureFour(M68K &c) { // 008838 (D4 the most health of the three's, D1 its table's entry)
        SetRam8(kPicture4, 0);
        if (!g_four || Ram8(kKept4) < 0x40 || Ram8(kFourth + kHealth) < static_cast<uint8_t>(c.d[4])) {
            return false;
        }
        for (int n = 0; n < kParts; n++) {
            SetRam32(kParts4 + 4u * n, 0);
        }
        SetRam8(kPicture4, 1);
        SetLow16(c.d[1], 0); // (the first's)
        return false;
    }
    bool PartFour(M68K &c) { // 00D2F4 (a part made: A0; the story's too, four_intro.cpp)
        IntroPart(c);
        if (Ram8(kPicture4) == 0) {
            return false;
        }
        const uint32_t part = c.a[0] & 0xFFFFFF;
        for (int n = 0; n < kParts; n++) {
            if (Ram32(kParts4 + 4u * n) == 0) {
                SetRam32(kParts4 + 4u * n, part);
                SetRam16(part + kY, static_cast<uint16_t>(0x100 - Ram16(part + kY)));
                break;
            }
        }
        return false;
    }
    bool DrawPartFour(M68K &c) { // 005BD4 (an object drawn: A0)
        if (Ram8(kPicture4) == 0) {
            return false;
        }
        const uint32_t part = c.a[0] & 0xFFFFFF;
        for (int n = 0; n < kParts; n++) {
            if (Ram32(kParts4 + 4u * n) == part) {
                const uint16_t attributes = Ram16(part + kAttributes);
                // (its colours 0, the Merc's, as the fourth's green; 1, the rifle's and trousers', as their green copy)
                const uint8_t colours = (attributes & 0x1F) == 1 || (attributes & 0x1F) == kColoursPicture4 ? kColoursPicture4 : kColours4;
                const uint16_t turned = Ram8(kPicture4) == 1 ? 0x40 : 0; // (the ending's, 2: not turned)
                SetRam16(part + kAttributes, static_cast<uint16_t>((attributes & ~0x1F) | turned | colours));
            }
        }
        return false;
    }

    // --- The ending (00E074 on, after the last mission): the players' records kept (A5+603D-603F) and cleared, so that
    // none is seen; the walk to the plane, three Mercs as objects (FF2320, FF23A0, FF2420: 00E166, from the list of the
    // one with the most health, 077040-077070: that one first, to the plane's door, then the two others); after it, each
    // who was in counting down a continue (00E7F6). The fourth's record kept and cleared as theirs (kEnd4); a fourth Merc
    // walking, the first's (its walk, 077460) from the third's start turned across the middle (+6 0x100 less it): the
    // fourth's in its green, or, with the fourth the one with the most health and the first's list taken (its Merc first
    // in its green, not turned: it walks to the door), the first's.
    constexpr uint32_t kEnd4 = kSpare + 0x7C8;      // byte: its record's +0 at the ending
    constexpr uint32_t kEndFirst4 = kSpare + 0x7C9; // byte: it is the one first
    constexpr uint32_t kFirstWalk = 0x077460;       // (the first's Merc walking, behind: the second's and third's lists)
    constexpr uint32_t kEndParts[3] = {kVars - 0x5CE0, kVars - 0x5C60, kVars - 0x5BE0};
    void PartList(std::initializer_list<uint32_t> parts) {
        int n = 0;
        for (const uint32_t part : parts) {
            SetRam32(kParts4 + 4u * n++, part);
        }
        for (; n < kParts; n++) {
            SetRam32(kParts4 + 4u * n, 0);
        }
    }
    bool EndHideFour(M68K &) { // 00E0C0 (the three's cleared)
        SetRam8(kEnd4, 0);
        SetRam8(kEndFirst4, 0);
        if (!g_four) {
            return false;
        }
        SetRam8(kEnd4, Ram8(kFourth));
        SetRam8(kFourth, 0);
        SetRam8(kCompanion4, 0);
        return false;
    }
    bool EndFirstFour(M68K &c) { // 00E166 (D1 the most health of the three's, A1 that one's list)
        if (Ram8(kEnd4) >= 0x40 && Ram8(kFourth + kHealth) >= static_cast<uint8_t>(c.d[1])) {
            c.a[1] = 0x077040;
            SetRam8(kEndFirst4, 1);
        }
        return false;
    }
    bool EndWalkFour(M68K &) { // 00E1D4 (the three Mercs made)
        if (Ram8(kEnd4) < 0x40) {
            return false;
        }
        uint32_t fourth = 0;
        for (int n = 39; n >= 0 && fourth == 0; n--) { // (a free object among theirs)
            const uint32_t o = kVars - 0x5CE0 + 0x80u * static_cast<uint32_t>(n);
            if (Ram8(o) == 0) {
                fourth = o;
            }
        }
        if (fourth == 0) {
            return false;
        }
        for (uint32_t n = 0; n < 0x80; n += 4) {
            SetRam32(fourth + n, Ram32(kEndParts[2] + n));
        }
        SetRam16(fourth + kY, static_cast<uint16_t>(0x100 - Ram16(kEndParts[2] + kY)));
        SetRam32(fourth + 0x4C, kFirstWalk);
        const bool first = Ram8(kEndFirst4) != 0;
        PartList({first ? kEndParts[0] : fourth});
        SetRam8(kPicture4, 2);
        return false;
    }
    bool EndCountFour(M68K &) { // 00E7F6 (after the walk: those who were in count down)
        SetRam8(kPicture4, 0);
        PartList({});
        if (g_four && Ram8(kEnd4) != 0) {
            SetRam8(kState4, 0x20);
            SetRam8(kDigit4, kDigitNew);
        }
        SetRam8(kEnd4, 0);
        return false;
    }

    bool There4() { // (in play at the tally: its record 40 or more, as 0081D2 asks of the three's)
        return g_four && Ram8(kFourth) >= 0x40;
    }
    bool Zero4() {
        return Ram32(kBonus4) == 0 && Ram32(kBonus4 + 4) == 0;
    }

    // --- The tally (008074 on): the time's bonus a step a frame to each player there (0081D2-008210: 000A2A), its own
    // bonus for its Mega Crashes left (+2C, 008E06's points each: 0083C6) given a step a frame (008408-0084A6, 008E0E's),
    // and its Mega Crashes made 3 (0084D6-008564)
    bool TimeStepFour(M68K &c) { // 008214
        if (There4()) {
            CallKeeping(c, 0x000A2A, [&] { SetLow8(c.d[0], kPoints4); });
        }
        return false;
    }
    bool BonusFour(M68K &c) { // 0083FC
        for (uint32_t n = 0; n < 8; n++) {
            SetRam8(kBonus4 + n, 0);
        }
        if (!There4()) {
            return false;
        }
        const uint8_t count = Ram8(kFourth + kMegaCrash);
        for (int n = (count >> 4) * 10 + (count & 0x0F); n > 0; n--) {
            CallKeeping(c, 0x000974, [&] {
                c.a[0] = kBonus4;
                c.a[1] = 0x008E06;
            });
        }
        return false;
    }
    bool BonusStepFour(M68K &c) { // 0084AA
        if (g_four && !Zero4()) {
            CallKeeping(c, 0x00099C, [&] {
                c.a[0] = kBonus4;
                c.a[1] = 0x008E0E;
            });
            CallKeeping(c, 0x000A2A, [&] { SetLow8(c.d[0], kPoints4); });
        }
        return false;
    }
    bool BonusLeftFour(M68K &c) { // 0084C2 (beq: the three's given)
        if (g_four && !Zero4()) {
            c.flagZ = false;
        }
        return false;
    }
    bool MegaCrashesFour(M68K &c) { // 008568 (D7 88: one made 3, the sound)
        if (There4() && Ram8(kFourth + kMegaCrash) < 3) {
            SetRam8(kFourth + kMegaCrash, 3);
            SetLow8(c.d[7], 0x88);
        }
        return false;
    }

    bool HideFour(M68K &) { // 008784
        if (!g_four) {
            return false;
        }
        SetRam16(kKept4, Ram16(kFourth));
        SetRam8(kFourth, 0);
        SetRam16(kKeptGun4, Ram16(kCompanion4)); // (its gun as the three's: 0087AE, put back at 008954)
        SetRam8(kCompanion4, 0);
        for (uint32_t n = 0; n < kShots * kShotSize; n += 4) {
            SetRam32(kShots4 + n, 0);
        }
        return false;
    }
    bool BackFour(M68K &c) { // 00896C
        if (!g_four) {
            return false;
        }
        SetRam16(kFourth, Ram16(kKept4));
        SetRam16(kKept4, 0);
        SetRam16(kCompanion4, Ram16(kKeptGun4));
        SetRam16(kKeptGun4, 0);
        SetRam8(kPicture4, 0); // (the scene's over: its parts' records are others' now)
        const uint8_t was = Ram8(kFourth);
        if (was != 0) {
            SetRam8(kFourth, 0x80);
            SetRam8(kFourth + 0x28, 4);
            SetRam8(kCompanion4 + 0x28, 5); // (008980)
            if (was < 0x40) {
                SetRam8(kCompanion4, 0); // (00898E)
                SetRam8(kFourth, 0);
                SetRam8(kFourth + 0x51, 0);
                SetRam8(kState4, 0x20);
                SetRam8(kDigit4, kDigitNew);
            }
        }
        CallFor4(c, 0x008CD0);
        return false;
    }
    bool PlaceFour(M68K &) { // 008A9E
        if (!g_four || Ram8(kFourth) != 0x80) {
            return false;
        }
        uint32_t beside = 0;
        for (int n = 0; n < kPlayers; n++) {
            if (Ram8(Player(n)) == 0x80) {
                beside = Player(n);
            }
        }
        uint16_t x = 96, y = 128;
        if (beside != 0) {
            x = static_cast<uint16_t>(Ram16(beside + kX) + 0x10);
            y = static_cast<uint16_t>(Ram16(beside + kY) + 0x10);
        }
        SetRam16(kFourth + kX, x);
        SetRam16(kFourth + kY, y);
        return false;
    }
} // namespace

namespace mercs::four {
void RegisterMission() {
    AddHook(0x008214, "TimeStepFour", TimeStepFour);
    AddHook(0x0083FC, "BonusFour", BonusFour);
    AddHook(0x0084AA, "BonusStepFour", BonusStepFour);
    AddHook(0x0084C2, "BonusLeftFour", BonusLeftFour);
    AddHook(0x008568, "MegaCrashesFour", MegaCrashesFour);
    AddHook(0x008784, "HideFour", HideFour);
    AddHook(0x00E0C0, "EndHideFour", EndHideFour);
    AddHook(0x00E166, "EndFirstFour", EndFirstFour);
    AddHook(0x00E1D4, "EndWalkFour", EndWalkFour);
    AddHook(0x00E7F6, "EndCountFour", EndCountFour);
    AddHook(0x008838, "PictureFour", PictureFour);
    AddHook(0x00D2F4, "PartFour", PartFour);
    AddHook(0x005BD4, "DrawPartFour", DrawPartFour);
    AddHook(0x00896C, "BackFour", BackFour);
    AddHook(0x008A9E, "PlaceFour", PlaceFour);
}
} // namespace mercs::four

} // namespace cps2recomp
