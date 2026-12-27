// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round's fourth player (four.cpp): a stage cleared (the game task's step 10, 00C346): the points each gets for
// it, and the knights shown with them. Most of it is each player's in turn, the third last (his turn is run again as the
// fourth's); here is what compares them all, by a branch for each way three can stand, and where the four stand. The text's
// four columns are four_screen.cpp's.
#include "four.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace knights;
    using namespace knights::four;

    constexpr uint32_t kClearBonus = 0xFFE84E; // long for each of the three (BCD; the fourth's: kHomeWords, by kRanges)
    constexpr uint32_t kTotals = 0xFFE7F0;     // ... the stage's points
    constexpr uint32_t kFourthTotal = kHomeWords + 8;
    constexpr uint32_t kCounted = 0xFF8A65, kMostBits = 0xFF8A66; // a bit for each: in the tally; with the most points

    uint32_t TotalAt(int n) {
        return n < 3 ? kTotals + static_cast<uint32_t>(n) * 4 : kFourthTotal;
    }

    // 00CC74: the clear bonus, by how each stands in the stage's count (+EB): three tables of a long a stage, the most first
    // (00D052, 00D072, 00D092); two players have the last two, one the last. Four: as three, the fourth place as the third.
    bool ClearBonus(M68K &c) {
        if (!Playing4()) {
            return false;
        }
        int playing = 0;
        for (int n = 0; n < 4; n++) {
            playing += Ram8(Record(n)) & 1;
        }
        for (int n = 0; n < 4; n++) {
            uint32_t bonus = 0;
            if ((Ram8(Record(n)) & 1) != 0) {
                const uint8_t count = Ram8(Record(n) + 0xEB);
                int before = 0; // (how many counts there are above his: two alike are one)
                for (int m = 0; m < 4; m++) {
                    const uint8_t other = Ram8(Record(m) + 0xEB);
                    bool first = (Ram8(Record(m)) & 1) != 0 && other > count;
                    for (int k = 0; k < m && first; k++) {
                        first = (Ram8(Record(k)) & 1) == 0 || Ram8(Record(k) + 0xEB) != other;
                    }
                    before += first;
                }
                const int table = std::min(std::max(3 - playing, 0) + before, 2);
                const uint8_t *points = Program(0x00D052 + static_cast<uint32_t>(table) * 0x20 + Ram8(kStage) * 4u);
                bonus = static_cast<uint32_t>(points[0]) << 24 | static_cast<uint32_t>(points[1]) << 16 |
                        static_cast<uint32_t>(points[2]) << 8 | points[3];
            }
            SetRam32(n < 3 ? kClearBonus + static_cast<uint32_t>(n) * 4 : kHomeWords, bonus);
        }
        Return(c);
        return true;
    }

    // 00D212: who has the most points (all those who have as many), whose total flashes; not one alone
    bool MostPoints(M68K &c) {
        if (!Playing4()) {
            return false;
        }
        const uint8_t counted = Ram8(kCounted);
        const auto in = [&](int n) { return n < 3 ? (counted >> n & 1) != 0 : Ram8(kHomeBits + 3) != 0; };
        uint32_t most = 0;
        int players = 0;
        for (int n = 0; n < 4; n++) {
            if (in(n)) {
                players++;
                most = std::max(most, Ram32(TotalAt(n)));
            }
        }
        uint8_t bits = 0, fourth = 0;
        for (int n = 0; n < 4 && players > 1; n++) {
            if (in(n) && Ram32(TotalAt(n)) == most) {
                (n < 3 ? bits : fourth) |= static_cast<uint8_t>(n < 3 ? 1 << n : kThirdsBit);
            }
        }
        SetRam8(kMostBits, bits);
        SetRam8(kHomeBits + 4, fourth);
        Return(c);
        return true;
    }
    // 00C5CC: the third's total has flashed: the fourth's
    bool Flashes(M68K &c) {
        if (g_four && Ram8(kHomeBits + 4) != 0) {
            SwapFourth();
            CallKeeping(c, 0x00D19C, [&] { c.a[0] = 0xFF000000 | kThird; });
            SwapFourth();
        }
        return false;
    }
    // 00C734: the totals counted down into the players' points: any left (the fourth's)
    bool AnyLeft(M68K &c) {
        if (!Playing4() || Ram32(kFourthTotal) == 0) {
            return false;
        }
        c.pc = 0x00C744;
        return true;
    }
    // 004A72, 004ABC: a button held, or pressed, by any of the players, to go on
    bool AnyHolds(M68K &c) {
        if (!g_four || (Ram8(kIn4) & 0x30) == 0) {
            return false;
        }
        c.pc = 0x004AB4;
        return true;
    }
    bool AnyPresses(M68K &c) {
        if (!g_four || (Ram8(kIn4) & ~Ram8(kIn4Before) & 0x30) == 0) {
            return false;
        }
        c.pc = 0x004B0A;
        return true;
    }

    // 0071C4: where each stands with his points (56, 184, 312 for three: 0071F8); 007202: among the guards after stage 3 (124, 188
    // and 268 for three: 00723C): of four, the outer two where they are, the second and the fourth between them
    bool Stands(M68K &c) {
        static bool inner = false; // (within this call only)
        if (!g_four || inner) {
            return false;
        }
        const bool points = c.pc == 0x0071C4;
        const uint32_t record = c.a[0] & 0xFFFFFF;
        const int n = Seat(record);
        inner = true;
        CallKeeping(c, c.pc);
        inner = false;
        if (points) {
            SetRam16(record + kX, static_cast<uint16_t>(40 + n * 96));
        } else if (n == 3) {
            SetRam16(record + kX, 222);
            SetRam16(record + kDepth, 60);
            SetRam8(record + 0x1F, Program(0x00723C + 2 * 8 + 4)[0]); // (turned as the third)
        } else if (n == 1 && Playing4()) {
            SetRam16(record + kX, 170);
        }
        Return(c);
        return true;
    }

    // 00D95C: the ending is set up, for the three knights (each of the records one of them, whoever played), and the fourth if he
    // has. He gives his name for the ranking with the others (step 8, by its bits: FFE85D who, FFE85F who has), and then the
    // panels' places are the game's again (the text to come goes through the map's lower half)
    constexpr int kWho = 1, kNamed = 2; // (of kHomeBits)
    bool EndingBegins(M68K &) {
        if (g_two) {
            int doubles = 0, played = 0, last = -1;
            for (int n = 0; n < Seats(); n++) {
                played |= Ram8(Record(n) + kInPlay) != 0 ? 1 << n : 0;
                if (IsDouble(Record(n))) {
                    doubles |= 1 << n;
                    last = n;
                }
            }
            SetRam8(kDoubles, static_cast<uint8_t>(doubles));
            SetRam8(kPlayed, static_cast<uint8_t>(played));
            SetRam8(kStandsIn, 0);
            // (the scene is Arthur's: where all are in and nobody is him, the last double is, till it is over)
            if (AtKnight(1, 0) == 0 && (played & 7) == 7 && last >= 0) {
                SetRam8(kStandsIn, static_cast<uint8_t>(last + 1));
                SetRam8(kStandsInFor, Ram8(Record(last) + kCharacter));
                SetRam8(Record(last) + kCharacter, 1);
            }
            for (int n = 0; n < Seats(); n++) { // (their palettes to be given anew)
                SetRam8(Record(n) + 0x2C, 0);
                SetRam8(kBodySeen + static_cast<uint32_t>(n), 0);
            }
        }
        if (g_four) {
            const bool played = Ram8(kHome) != 0;
            for (const uint32_t record : {kHomeBlow, kHomeShadow}) {
                SetRam16(record, 0);
            }
            SetRam8(kHomeBits, 0);
            SetRam16(kHome + kJoins, 0);
            SetRam8(kHomeBits + kWho, played ? kThirdsBit : 0);
            SetRam8(kHomeBits + kNamed, 0);
            if (!played) {
                PutPanelsBack();
            }
        }
        return false;
    }
    // The scene's doubles: those there were, but the one who is Arthur
    int SceneDoubles() {
        return Ram8(kStandsIn) == 0 ? Ram8(kDoubles) : Ram8(kDoubles) & ~(1 << (Ram8(kStandsIn) - 1));
    }
    bool SecondInScene(uint32_t record) { // (a double, and he whose double he is there too)
        const int seat = Seat(record);
        return g_two && Ending() && seat < 4 && (SceneDoubles() >> seat & 1) != 0 &&
               AtKnight(Ram8((record & 0xFFFFFF) + kCharacter), record) > 0;
    }
    // 012F20, 015722, 017DC6: where each stands in the ending's scene, by his knight (the table after each: 208, 80; 272, 68; 312,
    // 49). A double would be in the other: he is at the end of the line, right of the last and a little nearer, and a second
    // double (one of the three knights is then nobody's), or the one of three players, in the place that is empty
    bool StandsInScene(M68K &c) {
        if (!SecondInScene(c.a[0])) {
            return false;
        }
        const bool first = Ram8(kHome + kInPlay) != 0 && (SceneDoubles() & ((1 << Seat(c.a[0])) - 1)) == 0; // (of four)
        const uint32_t record = c.a[0] & 0xFFFFFF;
        uint16_t across = Ram8(record + kCharacter) == 0 ? 340 : 352, depth = 37; // (Lancelot holds his sword out to the right)
        for (int knight = 0; knight < 3 && !first; knight++) {
            if (AtKnight(knight, 0) == 0) {
                const uint8_t *place = Program(0x012F36 + static_cast<uint32_t>(knight) * 4);
                across = static_cast<uint16_t>(place[0] << 8 | place[1]);
                depth = static_cast<uint16_t>(place[2] << 8 | place[3]);
            }
        }
        SetRam16(record + kX, across);
        SetRam16(record + kDepth, depth);
        Return(c);
        return true;
    }
    // 012E34: Arthur waits. Whoever presses first goes to the grail (FFE85C 1); one who is not Arthur leaves it to him (2), and so
    // it is if nobody presses (FFE860 80). Of two Arthurs either can be first, and the other then waits for the end where he
    // stands (012ED8); left to him, it is not the double's
    bool ArthurWaits(M68K &c) {
        if (!g_two || !Ending() || Seat(c.a[0]) > 3) {
            return false;
        }
        constexpr uint32_t kAsked = 0xFFE85C, kAnswer = 0xFFE860;
        bool leaves = false;
        if (SecondInScene(c.a[0])) {
            leaves = Ram8(kAsked) != 0 || Ram8(kAnswer) == 0x80;
        } else {
            for (int n = 0; n < Seats(); n++) { // (the other on his way there)
                const uint32_t other = Record(n);
                leaves = leaves || (other != (c.a[0] & 0xFFFFFF) && Ram8(other + kInPlay) != 0 && Ram8(other + kCharacter) == 1 &&
                                    Ram8(other + 5) == 8);
            }
        }
        if (!leaves) {
            return false;
        }
        SetRam8((c.a[0] & 0xFFFFFF) + 5, 0x0A);
        c.pc = 0x012E06;
        return true;
    }
    // 00DCF8: the scene is over: the fourth goes with the three, and Arthur's stand-in is his own knight again
    bool SceneOver(M68K &) {
        if (g_two && Ending() && Ram8(kStandsIn) != 0) {
            SetRam8(Record(Ram8(kStandsIn) - 1) + kCharacter, Ram8(kStandsInFor));
            SetRam8(kStandsIn, 0);
        }
        if (g_four) {
            for (const uint32_t record : {kHome, kHomeBlow, kHomeShadow}) {
                SetRam16(record, 0);
            }
        }
        return false;
    }
    bool NamesGiven(M68K &c) { // 00DAA8
        if (!g_four || Ram8(kHomeBits + kWho) == Ram8(kHomeBits + kNamed)) {
            return false;
        }
        c.pc = 0x00DB74;
        return true;
    }
    bool NamesOver(M68K &) { // 00DAB8
        if (g_four) {
            PutPanelsBack();
        }
        return false;
    }
    // 00DDB8: the credits have gone up a line of 16 (FF8A6A how far): at three of them the game puts beside each knight of the cast
    // the name his player gave, the first it finds at that knight. Here it is he who had the knight's own colours, and under the
    // three, in lines the list has empty, each double has one: his knight's name in the second colours, and the name he gave.
    bool Cast(M68K &c) {
        if (!g_two) {
            return false;
        }
        const auto played = [](int n) { return n < 3 ? (Ram8(0xFFE85D) >> n & 1) != 0 : g_four && Ram8(kHomeBits + kWho) != 0; };
        const auto first = [&](int knight) { // (the one in the knight's own line)
            int found = -1;
            for (int n = 0; n < 4; n++) {
                const auto second = [](int who) { return (Ram8(kDoubles) >> who & 1) != 0; };
                if (played(n) && Ram8(Record(n) + kCharacter) == knight && (found < 0 || (second(found) && !second(n)))) {
                    found = n;
                }
            }
            return found;
        };
        constexpr uint32_t kLines = 0x04F00000, kLine = 0x00200000;    // (the first of the cast's lines, and to the next)
        constexpr int kKnights[3] = {1, 0, 2};                        // (Arthur, Lancelot, Perceval)
        constexpr uint32_t kNames[3] = {0x078372, 0x078348, 0x07839C}; // (their lines in the list: a word of colours, 18 letters)
        const uint32_t gone = Ram32(0xFF8A6A) - kLines;
        const int line = gone % kLine == 0 && gone / kLine < 5 ? static_cast<int>(gone / kLine) : -1;
        int whose = line >= 0 && line < 3 ? first(kKnights[line]) : -1;
        for (int n = 0, doubles = 0; n < 4 && line >= 3; n++) {
            const int knight = Ram8(Record(n) + kCharacter) % 3;
            if (!played(n) || first(knight) == n || doubles++ != line - 3) {
                continue;
            }
            whose = n;
            const uint8_t *list = Program(kNames[knight]);
            const int colours = SecondColours(knight, list[1]);
            for (uint32_t letter = 0; letter < 18; letter++) { // (each 2 x 2, down and then across, as 00DEB0)
                const int tile = 0x8800 + (list[2 + letter * 2] << 8 | list[3 + letter * 2]);
                for (uint32_t part = 0; part < 4; part++) {
                    const uint32_t cell = (c.a[1] & 0xFFFFFF) - 0x1200 + letter * 0x100 + (part >> 1) * 0x80 + (part & 1) * 4;
                    SetRam16(cell, static_cast<uint16_t>(tile + (part & 1) * 0x10 + (part >> 1)));
                    SetRam16(cell + 2, static_cast<uint16_t>(colours));
                }
            }
        }
        if (whose >= 0) {
            c.a[0] = 0xFF000000 | Record(whose);
        }
        c.pc = whose >= 0 ? 0x00DE30 : 0x00DE2E;
        return true;
    }

    // --- The ranking (01E316): fifty entries of 12 bytes: the points, the name, +7 the knight, +8 his level, +B just made. One a
    // double made has bit 7 of its knight set, and his badge in the second colours. The entries just made flash as they go by, at
    // most three (FF8ADE, how far up for each, 8000 none; FF8AB8 on, where each is): a fourth has a place of its own
    constexpr uint8_t kSecondBadge = 0x80;
    constexpr uint32_t kRow = kOwn + 0x34;     // long: the row being written for a double, its upper line; 0 none
    constexpr uint32_t kRowBelow = kOwn + 0x38; // ... its lower one
    constexpr uint32_t kFlash = kOwn + 0x3C;   // word: the fourth's, as the three's
    constexpr uint32_t kFlashAt = kOwn + 0x40; // two longs: where
    bool EntryMade(M68K &c) {                  // 01E0C6: a name given, the record's entry in (its last byte at A2)
        const uint32_t record = c.a[0] & 0xFFFFFF, knight = (c.a[2] & 0xFFFFFF) - 4;
        if (!g_two || knight < 0xFFE53A || knight >= 0xFFE792 || Ram32(knight - 7) != Ram32(record + kScore) ||
            Ram8(knight) != Ram8(record + kCharacter)) { // (it was not good enough)
            return false;
        }
        const int n = Seat(record);
        if (Ending() && Ram8(kStandsIn) == n + 1) {
            SetRam8(knight, Ram8(kStandsInFor));
        }
        if (Ending() ? (Ram8(kDoubles) >> n & 1) != 0 : IsDouble(record)) {
            SetRam8(knight, Ram8(knight) | kSecondBadge);
        }
        return false;
    }
    bool RankingBegins(M68K &) { // 01E32C
        if (g_two) {
            SetRam32(kRow, 0);
            SetRam16(kFlash, 0x8000);
        }
        return false;
    }
    bool RowBegins(M68K &c) { // 01E53E: an entry (A4) written, two lines of tiles (A1, A3)
        const uint32_t knight = (c.a[4] & 0xFFFFFF) + 7;
        if ((Ram8(knight) & kSecondBadge) != 0) {
            SetRam8(knight, Ram8(knight) & ~kSecondBadge); // (put back as the row ends)
            SetRam32(kRow, c.a[1] & 0xFFFFFF);
            SetRam32(kRowBelow, c.a[3] & 0xFFFFFF);
        }
        return false;
    }
    bool RowEnds(M68K &c) { // 01E672 (A4 at the entry's last byte)
        const uint32_t row = Ram32(kRow), knight = (c.a[4] & 0xFFFFFF) - 4;
        if (row == 0) {
            return false;
        }
        SetRam32(kRow, 0);
        const int which = Ram8(knight) % 3;
        SetRam8(knight, Ram8(knight) | kSecondBadge);
        if (g_two) {
            const uint32_t badge = 0xD00; // (after eight figures and three letters, 2 columns each, and a gap after both)
            const int colours = SecondColours(which, Ram8(row + badge + 3));
            for (uint32_t column = 0; column < 4; column++) {
                SetRam16(row + badge + column * 0x80 + 2, static_cast<uint16_t>(colours));
                SetRam16(Ram32(kRowBelow) + badge + column * 0x80 + 2, static_cast<uint16_t>(colours));
            }
        }
        return false;
    }
    bool FourthFlashes(M68K &c) { // 01E65E: an entry just made, the first two places taken
        if (g_four && (Ram16(0xFF8AE2) & 0x8000) == 0 && (Ram16(kFlash) & 0x8000) != 0) {
            SetRam32(kFlashAt, c.a[1]);
            SetRam32(kFlashAt + 4, c.a[3]);
            SetRam16(kFlash, static_cast<uint16_t>(c.d[0]));
        }
        return false;
    }
    bool FlashFourth(M68K &c) { // 01E474: none of the three flashes now
        if (!g_four || (Ram16(kFlash) & 0x8000) != 0 || Ram16(kFlash) != Ram16(0xFF8AD8)) {
            return false;
        }
        c.a[1] = Ram32(kFlashAt);
        c.a[3] = Ram32(kFlashAt + 4);
        c.a[2] = 0xFF000000 | kFlash;
        c.pc = 0x01E6CE;
        return true;
    }
} // namespace

namespace knights::four {
void RegisterTally() {
    AddHook(0x00DAA8, "NamesGiven", NamesGiven);
    AddHook(0x00DAB8, "NamesOver", NamesOver);
    AddHook(0x00DDB8, "Cast", Cast);
    AddHook(0x012F20, "StandsInScene1", StandsInScene);
    AddHook(0x015722, "StandsInScene2", StandsInScene);
    AddHook(0x017DC6, "StandsInScene3", StandsInScene);
    AddHook(0x012E34, "ArthurWaits", ArthurWaits);
    AddHook(0x00DCF8, "SceneOver", SceneOver);
    AddHook(0x01E0C6, "EntryMade", EntryMade);
    AddHook(0x01E32C, "RankingBegins", RankingBegins);
    AddHook(0x01E53E, "RowBegins", RowBegins);
    AddHook(0x01E672, "RowEnds", RowEnds);
    AddHook(0x01E65E, "FourthFlashes", FourthFlashes);
    AddHook(0x01E474, "FlashFourth", FlashFourth);
    AddHook(0x00D95C, "EndingBegins", EndingBegins);
    AddHook(0x00CC74, "ClearBonus", ClearBonus);
    AddHook(0x00D212, "MostPointsTally", MostPoints);
    AddHook(0x00C5CC, "Flashes", Flashes);
    AddHook(0x00C734, "AnyLeft", AnyLeft);
    AddHook(0x004A72, "AnyHolds", AnyHolds);
    AddHook(0x004ABC, "AnyPresses", AnyPresses);
    AddHook(0x0071C4, "Stands", Stands);
    AddHook(0x007202, "StandsEnd", Stands);
}
} // namespace knights::four

} // namespace cps2recomp
