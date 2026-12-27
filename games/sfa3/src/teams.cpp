// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter Alpha 3: the dramatic battle two against two (fight/dramatic.h's switch, its 2 vs 2 choices). The
// board's dramatic battle (A5+138 6) has the players' records (400, 800) against one of the computer's (C00); the
// fourth record (1000) is the computer's partner in the board's other modes of three (2 and 4: one player against two
// of the computer's, the Juni and Juli fight). Here the fourth record is brought in beside C00, as a second fighter
// of the right side, and every place of the game that, in mode 6, knows of three fighters is told of four:
//
//   - who pushes and clashes with whom (022EEA, 0249CC), whose shots hit whom (025078), whom each one faces and
//     goes for (02795E, 0279F8: the game's own chooser between two, 027A36, for each), a side's two in one state
//     (02AF7A), what is told to a side (024026), the hits a side has made (02E8E0);
//   - a side's knock-out (009ED0: both of it down), the time running out (00A846: the sides' health added up), the
//     rounds won (009E14), the winners' pose (00A0C0) and all four's being over (00A0F8); the right side's gauge
//     shared by its two (02F062, as mode 2's); its health bar showing its two by turns (0B8F74, 0B9082), their faces
//     in their own colours (0B9610, 0B975C);
//   - drawn: the list of the fighters in their order (02F64A: four, by their pose's depth as the game sorts three)
//     and its drawing (020DAA); the camera over all four (018690, 0187B6);
//   - the colours: the palette buffer has room for three fighters' five sets each (0-0E), the stage's after them, so
//     the fourth's are kept in work RAM nobody uses (kShadow: its colour effects work there, as on any fighter's) and
//     its first set, the one its body is drawn in, is copied each frame to the set 0E (C00's fifth, which nothing
//     draws in).
//
// The match goes as the board's dramatic battle does: the left side winning goes on to the next of the computer's
// opponents (the right side's people keep their characters), the right side winning is the left side's continue.
//
// Who plays whom (Variant): the board's own players (400, 800; the computer plays 800 when player 2 is not in) against
// two of the computer's; player 1 and the computer against player 2 and the computer (player 2 plays C00 and never
// comes in on the board's side); and four people, players 3 and 4 playing C00 and 1000. The people who play the right
// side choose their characters while the left side chooses (Picker: over the picture, with the stick and a button).
// The computer's second fighter is the next character after its first (kFighterNumbers).
//
// Work RAM from FF5000 to FF51FF is the game's never (cleared at the board's start, 000CCC, and not written after:
// watched over long runs): this keeps its things there, so save states and online play's rollback hold them.
#include "dramatic.h"
#include "sfa3.h"

#include <algorithm>
#include <cstdlib>
#include <string>

namespace cps2recomp {

int TeamsVariant(); // dramatic.cpp

namespace {
    using namespace sfa3;

    enum Variant { kOff, kBoard, kVsComputers, kWithComputers, kFour };

    constexpr uint32_t kPlayMode = 0xFF8138; // word: 6 the dramatic battle
    constexpr uint32_t kRecords[4] = {0xFF8400, 0xFF8800, 0xFF8C00, 0xFF9000};
    constexpr uint32_t kSlot = 0x5A;          // byte: which of its side's two (0, 1)
    constexpr uint32_t kHits = 0xCF;          // byte: the records this one may hit (bit n: kRecords[n])
    constexpr uint32_t kNumber = 0x101;       // byte: the record's number (bit 1: the right side's)
    constexpr uint32_t kControls = 0x11A, kControlsBefore = 0x11C; // words: the panel as the game reads it (01B096)
    constexpr uint32_t kHistory = 0x370;      // words +370-+376 the last four frames' controls, +37C +37E (0276F2)
    constexpr uint32_t kGrab = 0x67, kThrown = 0x263, kWins = 0x126, kPose = 0xB4, kHitCount = 0x5E, kComboShown = 0x329;
    constexpr uint32_t kColoursTo = 0x150; // long: where the fighter's colour sets are in the buffer (01F98A)
    constexpr uint32_t kDrawList = 0xFFEFFE; // words: the fighters in the order they are drawn (A5+6FFE)

    constexpr uint32_t kShadow = 0xFF5000;    // 0x100: the fourth's colour sets (01F95C copies five; 0303CA puts six back)
    constexpr uint32_t kShadowKey = 0xFF5100; // word: which (character, set) is there, plus 1; 0 none
    constexpr uint32_t kPicks = 0xFF5110;     // the pickers: 4 bytes each (character's index, ism, colour, ready)
    constexpr uint32_t kPickHeld = 0xFF5120;  // words: each picker's controls the frame before
    constexpr uint32_t kPicking = 0xFF5128;   // byte: the pickers may choose (until a match is set up)
    constexpr uint32_t kRightShown = 0xFF512A; // word: the right side's fighter its health bar shows now
    constexpr uint32_t kBroughtIn = 0xFF512C;  // byte: the fourth was brought in here (taken out when mode 6 ends)
    constexpr uint8_t kBodySet = 0x0E;
    constexpr uint32_t kBodyColours = 0x90C000 + kBodySet * 0x20;

    uint16_t g_held[4] = {}; // each person's controls this frame, as the port gave them

    Variant Chosen() {
        const int v = TeamsVariant();
        return v >= kOff && v <= kFour ? static_cast<Variant>(v) : kOff;
    }
    bool TwoVsTwo() {
        return Chosen() >= kVsComputers && dramatic::Wanted() && !PlusSet();
    }
    // A dramatic battle of two against two is on
    bool Teams() {
        return TwoVsTwo() && Ram16(kPlayMode) == 6 && Ram8(kRecords[3]) != 0;
    }
    bool Right(int i) {
        return i >= 2;
    }
    int IndexOf(uint32_t record) {
        record &= 0xFFFFFF;
        for (int i = 0; i < 4; i++) {
            if (record == kRecords[i]) return i;
        }
        return -1;
    }
    // The person who plays a record of the right side (2: C00, 3: 1000), or -1: the computer
    int Person(int i) {
        switch (Chosen()) {
        case kWithComputers: return i == 2 ? 1 : -1;
        case kFour: return i == 2 ? 2 : i == 3 ? 3 : -1;
        default: return -1;
        }
    }
    // The pickers: 0 for C00's person, 1 for 1000's
    int Pickers() {
        return Chosen() == kFour ? 2 : Chosen() == kWithComputers ? 1 : 0;
    }
    uint32_t Pick(int picker) {
        return kPicks + static_cast<uint32_t>(picker) * 4;
    }
    bool KnockedOut(int i) {
        return static_cast<int16_t>(Ram16(kRecords[i] + kHealth)) < 0;
    }
    // A person's controls as the game keeps a panel (01B096): the stick in bits 0-3, the punches 8-10, the kicks
    // 12-14, Start 15
    uint16_t PanelWord(uint16_t held) {
        return static_cast<uint16_t>((held & 0x0F) | (((held >> 4) & 7) << 8) | (((held >> 7) & 7) << 12) |
                                     ((held & kStart) ? 0x8000 : 0));
    }
    void SetWord(uint32_t &reg, uint16_t value) {
        reg = (reg & 0xFFFF0000) | value;
    }
    // (the game's routines called from a hook, with every register as it was after)
    void CallKeeping(M68K &c, uint32_t address) {
        uint32_t d[8], a[8];
        std::copy(std::begin(c.d), std::end(c.d), d);
        std::copy(std::begin(c.a), std::end(c.a), a);
        Call(c, address);
        std::copy(std::begin(d), std::end(d), c.d);
        std::copy(std::begin(a), std::end(a), c.a);
    }

    // --- the match ---

    // The character a picker has, and the computer's second (the next fighter after the first)
    uint8_t PickedCharacter(int picker) {
        return kFighterNumbers[Ram8(Pick(picker)) % kFighters];
    }
    uint8_t PickedIsm(int picker) {
        static constexpr uint8_t kIsms[3] = {0xFF, 0x00, 0x01}; // X, A, V
        return kIsms[Ram8(Pick(picker) + 1) % 3];
    }
    uint8_t Partner(uint8_t first) {
        for (int n = 0; n < kFighters; n++) {
            if (kFighterNumbers[n] == first) return kFighterNumbers[(n + 1) % kFighters];
        }
        return kFighterNumbers[0];
    }
    void Seat(int i, uint8_t character, uint8_t ism, uint8_t colour, bool computer) {
        const uint32_t r = kRecords[i];
        SetRam8(r + kCharacter, character);
        SetRam8(r + kIsm, ism);
        SetRam8(r + kColourChoice, colour);
        SetRam8(r + kComputer, computer ? 1 : 0);
    }

    // 009424: the dramatic battle's match set up (400, 800 against C00). The fourth brought in, and the right side's
    // people given their picks
    bool MatchSetUp(M68K &) {
        if (!TwoVsTwo() || Ram16(kPlayMode) != 6) {
            return false;
        }
        const uint32_t r = kRecords[3];
        SetRam8(r + kActive, 1);
        SetRam8(r + 0x01, 0);
        SetRam8(r + 0x02, 0);
        SetRam8(r + kNumber, 3);
        const uint32_t c00 = kRecords[2];
        if (Chosen() == kWithComputers) {
            SetRam8(kRecords[1] + kComputer, 1);
        }
        if (Pickers() >= 1) {
            Seat(2, PickedCharacter(0), PickedIsm(0), Ram8(Pick(0) + 2) & 1, false);
        }
        if (Pickers() == 2) {
            Seat(3, PickedCharacter(1), PickedIsm(1), Ram8(Pick(1) + 2) & 1, false);
        } else {
            const uint8_t first = Ram8(c00 + kCharacter);
            Seat(3, Partner(first), Ram8(c00 + kIsm), 0, true);
        }
        // (one character twice on a side: the other colours)
        if (Ram8(r + kCharacter) == Ram8(c00 + kCharacter) && Ram8(r + kColourChoice) == Ram8(c00 + kColourChoice)) {
            SetRam8(r + kColourChoice, Ram8(c00 + kColourChoice) ^ 1);
        }
        SetRam16(kRecords[1] + kOpponent, static_cast<uint16_t>(kRecords[3]));
        SetRam16(r + kOpponent, static_cast<uint16_t>(kRecords[1]));
        SetRam8(kPicking, 0);
        SetRam8(kBroughtIn, 1);
        return false;
    }

    // 02BDF2: a fighter's side, its place in it and whom it may hit, set as a round begins (02BDD6, by the mode)
    bool RoundSides(M68K &c) {
        const int i = IndexOf(c.a[6]);
        if (i < 0 || !Teams()) {
            return false;
        }
        const uint32_t r = kRecords[i];
        SetRam8(r + kSide, Right(i) ? 1 : 0);
        SetRam8(r + kSlot, static_cast<uint8_t>(i & 1));
        SetRam8(r + kHits, Right(i) ? 0x03 : 0x0C);
        return false;
    }

    // 02C0AC: a fighter's first colour set in the palette buffer (by the mode: 0, 5, 0A); the fourth's is 0E
    bool ColourSet(M68K &c) {
        if (IndexOf(c.a[6]) != 3 || !Teams()) {
            return false;
        }
        SetRam8(kRecords[3] + kColourSet, kBodySet);
        Return(c);
        return true;
    }

    // 0B9610 and 0B975C: a health bar's face sets its fighter's (A4, A3) first colour set again, from copies of 02C0AC's
    // table (0B9622, 0B976E)
    template <int kRegister>
    bool FaceColourSet(M68K &c) {
        if (IndexOf(c.a[kRegister]) != 3 || !Teams()) {
            return false;
        }
        SetRam8(kRecords[3] + kColourSet, kBodySet);
        return false;
    }

    // 02775A: the players' controls kept (0276E2 on), before the fighters run. The right side's people's controls
    // as the game keeps a player's; the fourth's colours made and its body's copied to the buffer
    bool BeforeFighters(M68K &c) {
        if (!Teams()) {
            return false;
        }
        for (int i = 2; i < 4; i++) {
            const int person = Person(i);
            if (person < 0) {
                continue;
            }
            const uint32_t r = kRecords[i];
            const uint16_t word = PanelWord(g_held[person]);
            SetRam16(r + kControlsBefore, Ram16(r + kControls));
            SetRam16(r + kControls, word);
            SetRam16(r + kHistory + 6, Ram16(r + kHistory + 4));
            SetRam16(r + kHistory + 4, Ram16(r + kHistory + 2));
            SetRam16(r + kHistory + 2, Ram16(r + kHistory));
            SetRam16(r + kHistory + 0xE, Ram16(r + kHistory + 0xC));
            SetRam16(r + kHistory, word & 0xF70F);
            SetRam16(r + kHistory + 0xC, word & 0xF70F);
        }
        // (for tests, SFA3_TEAMS_WEAK=right or left: that side's health no more than 8, so that the other wins)
        static const char *const weak = std::getenv("SFA3_TEAMS_WEAK");
        for (int i = weak && weak[0] == 'l' ? 0 : 2, last = i + 2; weak && i < last; i++) {
            if (static_cast<int16_t>(Ram16(kRecords[i] + kHealth)) > 8) SetRam16(kRecords[i] + kHealth, 8);
        }
        const uint32_t r = kRecords[3];
        const int set = (static_cast<int8_t>(Ram8(r + kIsm)) + 1) * 2 + (Ram8(r + kColourChoice) & 1);
        const uint16_t key = static_cast<uint16_t>((Ram8(r + kCharacter) << 8 | set) + 1);
        if (Ram16(kShadowKey) != key || (Ram32(r + kColoursTo) & 0xFFFFFF) != kShadow) {
            const uint32_t a4 = c.a[4], a1 = c.a[1];
            c.a[4] = r;
            c.a[1] = kShadow;
            CallKeeping(c, At(0x01F95C));
            c.a[4] = a4;
            c.a[1] = a1;
            SetRam16(kShadowKey, key);
        }
        // (each colour's top four bits are its brightness, which the game's fades set in the buffer: kept there)
        const uint16_t brightness = Ram16(kBodyColours) & 0xF000;
        for (uint32_t n = 0; n < 0x20; n += 2) {
            SetRam16(kBodyColours + n, static_cast<uint16_t>(brightness | (Ram16(kShadow + n) & 0x0FFF)));
        }
        return false;
    }

    // 022EEA: the fighters pushed apart, by the mode's pairs: each of one side with each of the other
    bool PushPairs(M68K &c) {
        if (!Teams()) {
            return false;
        }
        for (int a = 0; a < 2; a++) {
            for (int b = 2; b < 4; b++) {
                c.a[6] = kRecords[a];
                c.a[1] = kRecords[b];
                Call(c, At(0x023104));
            }
        }
        Return(c);
        return true;
    }

    // 0249CC: two fighters' attacks meeting, by the mode's pairs (024A80 for each, +298 cleared first)
    bool ClashPairs(M68K &c) {
        if (!Teams()) {
            return false;
        }
        for (int a = 0; a < 2; a++) {
            for (int b = 2; b < 4; b++) {
                SetRam8(kRecords[a] + 0x298, 0);
                SetRam8(kRecords[b] + 0x298, 0);
                c.a[6] = kRecords[a];
                c.a[4] = kRecords[b];
                Call(c, At(0x024A80));
            }
        }
        Return(c);
        return true;
    }

    // 025078: a thing thrown (A6) tested against the fighters of the other side (0250FA, A1 each)
    bool ShotTargets(M68K &c) {
        if (!Teams()) {
            return false;
        }
        const uint32_t shot = c.a[6] & 0xFFFFFF;
        if (Ram8(shot) == 1) {
            const int first = Ram8(shot + kSide) ? 0 : 2;
            for (int i = first; i < first + 2; i++) {
                c.a[1] = kRecords[i];
                c.a[6] = shot;
                Call(c, At(0x0250FA));
            }
        }
        Return(c);
        return true;
    }

    // 02795E: each fighter turned to face the one it goes for (0279CA)
    bool Facing(M68K &c) {
        if (!Teams()) {
            return false;
        }
        for (const uint32_t r : kRecords) {
            c.a[0] = r;
            Call(c, At(0x0279CA));
        }
        Return(c);
        return true;
    }

    // 0279F8: whom each fighter goes for (+38): mode 6 has C00 choose between 400 and 800; here each of the four
    // chooses between the other side's two, by the game's own chooser (027A36: A0 the chooser, A1 and A2 the two)
    bool Targets(M68K &c) {
        if (!Teams()) {
            return false;
        }
        for (int i = 0; i < 4; i++) {
            const int other = Right(i) ? 0 : 2;
            c.a[0] = kRecords[i];
            c.a[1] = kRecords[other];
            c.a[2] = kRecords[other + 1];
            Call(c, At(0x027A36));
        }
        Return(c);
        return true;
    }

    // 02AF7A: the other side's two of A6 (into A0, A1), for its test of both in one state (02AF86)
    bool OtherSide(M68K &c) {
        if (!Teams()) {
            return false;
        }
        const int other = (Ram8((c.a[6] & 0xFFFFFF) + kNumber) & 2) ? 0 : 2;
        c.a[0] = kRecords[other];
        c.a[1] = kRecords[other + 1];
        Spend(c, 40);
        c.pc = At(0x02AF86);
        return true;
    }

    // 024026: D0 told to A0 (+B4) and, where a side has two, to both of A0's side
    bool TellSide(M68K &c) {
        if (!Teams()) {
            return false;
        }
        const uint32_t to = c.a[0] & 0xFFFFFF;
        const uint8_t value = static_cast<uint8_t>(c.d[0]);
        SetRam8(to + kPose, value);
        const int first = (Ram8(to + kNumber) & 2) ? 2 : 0;
        SetRam8(kRecords[first] + kPose, value);
        SetRam8(kRecords[first + 1] + kPose, value);
        Return(c);
        return true;
    }

    // 02E8E0: the hits each side has made, shown on the other's (+329: the most 99)
    bool HitCounts(M68K &c) {
        if (!Teams()) {
            return false;
        }
        const int left = std::min(0x63, Ram8(kRecords[0] + kHitCount) + Ram8(kRecords[1] + kHitCount));
        const int right = std::min(0x63, Ram8(kRecords[2] + kHitCount) + Ram8(kRecords[3] + kHitCount));
        for (int i = 0; i < 4; i++) {
            SetRam8(kRecords[i] + kComboShown, static_cast<uint8_t>(Right(i) ? left : right));
        }
        Return(c);
        return true;
    }

    // 02F062: the right side's gauge filled: the first's, copied to the second (as mode 2 does: 02F026)
    bool RightGauge(M68K &c) {
        if (!Teams()) {
            return false;
        }
        Spend(c, 10);
        c.pc = At(0x02F026);
        return true;
    }

    // 009ED0: the sides knocked out (D0: 1 the right side, 2 the left): a side is when both of it are down
    bool KnockOuts(M68K &c) {
        if (!Teams()) {
            return false;
        }
        uint32_t d0 = 0;
        if (KnockedOut(2) && KnockedOut(3)) d0 += 1;
        if (KnockedOut(0) && KnockedOut(1)) d0 += 2;
        c.d[0] = d0;
        Return(c);
        return true;
    }

    // 00A846: the time run out: the side with more health between its two wins the round (A5+10C: 1 the left, 2 the
    // right, 3 even)
    bool TimeOver(M68K &c) {
        if (!Teams()) {
            return false;
        }
        auto health = [](int i) { return static_cast<int>(static_cast<int16_t>(Ram16(kRecords[i] + kHealth))); };
        const int left = health(0) + health(1), right = health(2) + health(3);
        SetRam8(kRoundResult, left == right ? 3 : left > right ? 1 : 2);
        Return(c);
        return true;
    }

    // 009E14: the round's winner's rounds counted (A0 its first; mode 6 counts 800's with 400's); the right side's
    // second's too
    bool RoundWon(M68K &c) {
        if (!Teams() || !(Ram8((c.a[0] & 0xFFFFFF) + kNumber) & 2)) {
            return false;
        }
        SetRam8(kRecords[3] + kWins, Ram8(kRecords[3] + kWins) + 1);
        return false;
    }

    // 00A0C0: the winners' pose (bit 7 of +B4): both of the winning side
    bool WinnersPose(M68K &c) {
        if (!Teams()) {
            return false;
        }
        const int first = (Ram8((c.a[6] & 0xFFFFFF) + kNumber) & 2) ? 2 : 0;
        for (int i = first; i < first + 2; i++) {
            SetRam8(kRecords[i] + kPose, Ram8(kRecords[i] + kPose) | 0x80);
        }
        Return(c);
        return true;
    }

    // 00A0F8: the result waits for every fighter's pose to be over (A5+10B, bit n record n's; D0 the mode's, 7 for
    // mode 6): all four
    bool PosesOver(M68K &c) {
        if (!Teams()) {
            return false;
        }
        SetWord(c.d[0], 0x0F);
        return false;
    }

    // 0B8F74 and 0B9082: the health bars' fighters by the mode. Mode 6 has the bar of the players' side show 400 and
    // 800 by turns and the other C00 (bit 0 of the bars' +31 says which bar is which). Here that one shows C00 and 1000
    // by turns too, as 0B92FA does a pair (the one down never, else each for 64 frames of A5+80), the one shown kept
    // here (kRightShown: the game keeps its pair's at the bars' +34, which both bars share); then on as the players'
    // pair goes, its face and name too (0B8FBC, 0B90CA: A3 the one shown)
    template <bool kLeft>
    bool HealthBar(M68K &c) {
        const bool playersBar = (Ram8((c.a[6] & 0xFFFFFF) + 0x31) & 1) != 0;
        if (!Teams() || playersBar == kLeft) {
            return false;
        }
        uint32_t shown = 0xFF0000 | Ram16(kRightShown);
        if (KnockedOut(3)) {
            shown = kRecords[2];
        } else if (KnockedOut(2)) {
            shown = kRecords[3];
        } else {
            const uint8_t step = Ram8(0xFF8080);
            if ((step & 0x3F) == 0) {
                shown = (step & 0x40) ? kRecords[3] : kRecords[2];
            }
            if (shown != kRecords[2] && shown != kRecords[3]) {
                shown = kRecords[2];
            }
        }
        SetRam16(kRightShown, static_cast<uint16_t>(shown));
        c.a[3] = 0xFFFF0000 | (shown & 0xFFFF);
        Spend(c, 80);
        c.pc = kLeft ? At(0x0B8FBC) : At(0x0B90CA);
        return true;
    }

    // 02F64A: the fighters in the order they are drawn, by their poses' depth (byte +F of the frame at +1C), as the
    // game sorts three; while one holds another, the game's three and the fourth last
    bool DrawOrder(M68K &c) {
        if (!Teams()) {
            return false;
        }
        bool holding = false;
        for (const uint32_t r : kRecords) {
            holding = holding || Ram8(r + kGrab) != 0;
        }
        if (holding) {
            SetRam16(kDrawList + 6, static_cast<uint16_t>(kRecords[3]));
            return false;
        }
        uint32_t order[4] = {kRecords[2], kRecords[0], kRecords[1], kRecords[3]};
        auto depth = [](uint32_t r) { return Program(Ram32(r + kFrame) & 0xFFFFFF)[0xF]; };
        std::stable_sort(std::begin(order), std::end(order), [&](uint32_t a, uint32_t b) { return depth(a) < depth(b); });
        for (int n = 0; n < 4; n++) {
            SetRam16(kDrawList + 2 * n, static_cast<uint16_t>(order[n]));
        }
        Return(c);
        return true;
    }

    // 020DAA: the fighters drawn from the list (020F02 each): four
    bool DrawFighters(M68K &c) {
        if (!Teams()) {
            return false;
        }
        c.a[3] = kDrawList;
        SetWord(c.d[6], 3);
        Spend(c, 30);
        c.pc = At(0x020DC8);
        return true;
    }

    // 018690 and 0187B6: mode 6's three fighters' extent for the camera (D0 the least, D1 the most): across, each one's
    // x less and more its half width; up, its height. Those thrown are where their thrower is, and left out
    template <bool kAcross>
    bool CameraSpan(M68K &c) {
        if (!Teams()) {
            return false;
        }
        bool any = false;
        for (const uint32_t r : kRecords) {
            any = any || !Ram8(r + kThrown);
        }
        int low = 0x7FFF, high = -0x8000;
        for (const uint32_t r : kRecords) {
            if (any && Ram8(r + kThrown)) {
                continue;
            }
            const int at = static_cast<int16_t>(Ram16(r + (kAcross ? kX : kY)));
            const int half = kAcross ? static_cast<int16_t>(Ram16(r + kHalfWidth)) : 0;
            low = std::min(low, at - half);
            high = std::max(high, at + half);
        }
        SetWord(c.d[0], static_cast<uint16_t>(low));
        SetWord(c.d[1], static_cast<uint16_t>(high));
        Spend(c, 120);
        Return(c);
        return true;
    }

    // --- the pickers ---

    // While the left side chooses (until the match is set up), the right side's people choose theirs over the
    // picture: left and right the character, up and down the ism, a punch or a kick the colours (and ready)
    void Picking() {
        if (!TwoVsTwo() || !Ram8(kPicking)) {
            return;
        }
        for (int p = 0; p < Pickers(); p++) {
            const int person = Person(2 + p);
            const uint16_t held = g_held[person];
            const uint16_t before = Ram16(kPickHeld + 2 * p);
            const uint16_t pressed = held & ~before;
            SetRam16(kPickHeld + 2 * p, held);
            const uint32_t at = Pick(p);
            if (pressed & kRight) SetRam8(at, static_cast<uint8_t>((Ram8(at) + 1) % kFighters));
            if (pressed & kLeft) SetRam8(at, static_cast<uint8_t>((Ram8(at) + kFighters - 1) % kFighters));
            if (pressed & kUp) SetRam8(at + 1, static_cast<uint8_t>((Ram8(at + 1) + 2) % 3));
            if (pressed & kDown) SetRam8(at + 1, static_cast<uint8_t>((Ram8(at + 1) + 1) % 3));
            if (pressed & (kPunch1 | kPunch2 | kPunch3)) {
                SetRam8(at + 2, 0);
                SetRam8(at + 3, 1);
            }
            if (pressed & (kKick1 | kKick2 | kKick3)) {
                SetRam8(at + 2, 1);
                SetRam8(at + 3, 1);
            }
        }
    }

    std::vector<HudLine> g_lines; // (this source's lines on the HUD now)

    void ShowPicks() {
        std::vector<HudLine> lines;
        if (TwoVsTwo() && Ram8(kPicking) && Pickers() > 0) {
            static constexpr const char *kIsmNames[3] = {"X-ism", "A-ism", "V-ism"};
            for (int p = 0; p < Pickers(); p++) {
                const uint32_t at = Pick(p);
                const char *name = kCharacterNames[PickedCharacter(p)];
                std::string text = "P" + std::to_string(Person(2 + p) + 1) + ": < " + (name ? name : "?") + " >  " +
                                   kIsmNames[Ram8(at + 1) % 3] + (Ram8(at + 3) ? (Ram8(at + 2) ? "  kick colours" : "  punch colours") : "");
                // (below the character choice's map on its left, clear of its faces and of the banner under it)
                HudLine line{0.03f, 0.74f + 0.06f * static_cast<float>(p), -1, text};
                line.r = p == 0 ? 255 : 120;
                line.g = 220;
                line.b = p == 0 ? 120 : 255;
                lines.push_back(line);
            }
        }
        // (the HUD is others' too, and may have been cleared since: the lines put back where they are not there)
        const bool there = std::all_of(g_lines.begin(), g_lines.end(), [](const HudLine &line) {
            return std::find(Hud().begin(), Hud().end(), line) != Hud().end();
        });
        if (lines == g_lines && there) {
            return;
        }
        std::vector<HudLine> all;
        for (const HudLine &line : Hud()) {
            if (std::find(g_lines.begin(), g_lines.end(), line) == g_lines.end()) {
                all.push_back(line);
            }
        }
        all.insert(all.end(), lines.begin(), lines.end());
        g_lines = std::move(lines);
        SetHud(std::move(all));
    }

} // namespace

// Before the board runs a frame: each person's controls kept; players 3 and 4 never on the board (its kicks' lines),
// nor player 2 where it plays the right side
void TeamsBeforeFrame(Machine &machine) {
    for (int n = 0; n < 4; n++) {
        g_held[n] = machine.players[n];
    }
    // (the game clears its own three records for a game begun, but not the fourth, which a game of mode 0 would run)
    if (Ram8(kBroughtIn) && Ram16(kPlayMode) != 6) {
        SetRam8(kRecords[3] + kActive, 0);
        SetRam8(kBroughtIn, 0);
    }
    if (!TwoVsTwo()) {
        return;
    }
    if (Chosen() == kFour) {
        machine.players[2] = machine.players[3] = 0;
    }
    if (Chosen() == kWithComputers) {
        machine.players[1] = static_cast<uint16_t>(machine.players[1] & kCoin);
    }
    Picking();
}

// A player has put itself in (dramatic.cpp's 008F1A): the pickers start
void TeamsPlayerIn() {
    if (TwoVsTwo()) {
        SetRam8(kPicking, 1);
    }
}

void TeamsFrame(Machine &) {
    ShowPicks();
}

// The people in a match online: four with players 3 and 4
int TeamsMatchPlayers() {
    return Chosen() == kFour ? 4 : 2;
}

void RegisterTeams() {
    if (PlusSet()) {
        return;
    }
    TheGame().matchPlayers = TeamsMatchPlayers;
    // (online, who plays where: four people, players 1 and 2 the left side and 3 and 4 the right; else as the port has it)
    TheGame().matchOwner = [](int side, int pick) { return Chosen() == kFour ? 2 * side + pick : side + 2 * pick; };
    AddHook(HookAt(At(0x009424)), "TeamsMatchSetUp", MatchSetUp);
    AddHook(HookAt(At(0x02BDF2)), "TeamsRoundSides", RoundSides);
    AddHook(HookAt(At(0x02C0AC)), "TeamsColourSet", ColourSet);
    AddHook(HookAt(At(0x0B9610)), "TeamsFaceColourSet", FaceColourSet<4>);
    AddHook(HookAt(At(0x0B975C)), "TeamsPairFaceColourSet", FaceColourSet<3>);
    AddHook(HookAt(At(0x02775A)), "TeamsBeforeFighters", BeforeFighters);
    AddHook(HookAt(At(0x022EEA)), "TeamsPushPairs", PushPairs);
    AddHook(HookAt(At(0x0249CC)), "TeamsClashPairs", ClashPairs);
    AddHook(HookAt(At(0x025078)), "TeamsShotTargets", ShotTargets);
    AddHook(HookAt(At(0x02795E)), "TeamsFacing", Facing);
    AddHook(HookAt(At(0x0279F8)), "TeamsTargets", Targets);
    AddHook(HookAt(At(0x02AF7A)), "TeamsOtherSide", OtherSide);
    AddHook(HookAt(At(0x024026)), "TeamsTellSide", TellSide);
    AddHook(HookAt(At(0x02E8E0)), "TeamsHitCounts", HitCounts);
    AddHook(HookAt(At(0x02F062)), "TeamsRightGauge", RightGauge);
    AddHook(HookAt(At(0x009ED0)), "TeamsKnockOuts", KnockOuts);
    AddHook(HookAt(At(0x00A846)), "TeamsTimeOver", TimeOver);
    AddHook(HookAt(At(0x009E14)), "TeamsRoundWon", RoundWon);
    AddHook(HookAt(At(0x00A0C0)), "TeamsWinnersPose", WinnersPose);
    AddHook(HookAt(At(0x00A0F8)), "TeamsPosesOver", PosesOver);
    AddHook(HookAt(At(0x0B8F74)), "TeamsLeftBar", HealthBar<true>);
    AddHook(HookAt(At(0x0B9082)), "TeamsRightBar", HealthBar<false>);
    AddHook(HookAt(At(0x02F64A)), "TeamsDrawOrder", DrawOrder);
    AddHook(HookAt(At(0x020DAA)), "TeamsDrawFighters", DrawFighters);
    AddHook(HookAt(At(0x018690)), "TeamsCameraAcross", CameraSpan<true>);
    AddHook(HookAt(At(0x0187B6)), "TeamsCameraUp", CameraSpan<false>);
}

} // namespace cps2recomp
